/*
 * Button Driver for ESP32-H2 Remote Control
 * 
 * Implements GPIO interrupt-based button detection with software debouncing
 */

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "button_driver.h"

static const char *TAG = "BUTTON_DRIVER";

/* Global variables */
static QueueHandle_t button_evt_queue = NULL;
static button_config_t *button_configs = NULL;
button_callback_t button_callback = NULL;  // Non-static so it can be set externally
static uint8_t button_count = 0;

/* GPIO interrupt handler (runs in ISR context) */
static void IRAM_ATTR button_isr_handler(void *arg)
{
    button_config_t *btn = (button_config_t *)arg;
    xQueueSendFromISR(button_evt_queue, btn, NULL);
}

/**
 * @brief Enable or disable GPIO interrupts for all buttons
 */
static void button_driver_gpios_intr_enabled(bool enabled)
{
    for (int i = 0; i < button_count; i++) {
        if (enabled) {
            gpio_intr_enable(button_configs[i].gpio_num);
        } else {
            gpio_intr_disable(button_configs[i].gpio_num);
        }
    }
}

/**
 * @brief Button detection task with debouncing
 * 
 * This task waits for button events from the ISR, debounces them,
 * and calls the registered callback on valid button presses.
 */
static void button_detection_task(void *arg)
{
    button_config_t button_event;
    button_state_t button_state = BUTTON_IDLE;
    bool event_active = false;
    gpio_num_t active_gpio = GPIO_NUM_NC;

    ESP_LOGI(TAG, "Button detection task started");

    for (;;) {
        /* Wait for button event from ISR */
        if (xQueueReceive(button_evt_queue, &button_event, portMAX_DELAY)) {
            active_gpio = button_event.gpio_num;
            button_driver_gpios_intr_enabled(false);
            event_active = true;
            
            ESP_LOGI(TAG, "Button interrupt received on GPIO %d (Button %d)", 
                     active_gpio, button_event.button_id);
        }

        /* Simple approach: any interrupt = button press */
        ESP_LOGI(TAG, "Treating interrupt as button press for Button %d", button_event.button_id);
        
        /* Small delay to let bounce settle */
        vTaskDelay(pdMS_TO_TICKS(50));
        
        /* Call callback */
        if (button_callback) {
            ESP_LOGI(TAG, "BUTTON %d PRESSED! Calling callback", button_event.button_id);
            button_callback(button_event.button_id);
        }
        
        /* Re-enable interrupts and reset */
        button_state = BUTTON_IDLE;
        button_driver_gpios_intr_enabled(true);
        event_active = false;
    }
}

/**
 * @brief Initialize GPIO configuration for all buttons
 */
static bool button_driver_gpio_init(button_config_t *buttons, uint8_t count)
{
    gpio_config_t io_conf = {};
    uint64_t pin_bit_mask = 0;

    /* Store button configurations */
    button_configs = buttons;
    button_count = count;

    /* Build pin mask for all buttons */
    for (int i = 0; i < count; i++) {
        pin_bit_mask |= (1ULL << buttons[i].gpio_num);
        ESP_LOGI(TAG, "Configuring Button %d on GPIO %d", 
                 buttons[i].button_id, buttons[i].gpio_num);
    }

    /* Configure GPIO:
     * - Interrupt on negative edge (button press)
     * - Input mode
     * - Pull-up enabled (for active-low buttons)
     */
    io_conf.intr_type = GPIO_INTR_NEGEDGE;
    io_conf.pin_bit_mask = pin_bit_mask;
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;

    esp_err_t ret = gpio_config(&io_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "GPIO config failed: %s", esp_err_to_name(ret));
        return false;
    }

    /* Create queue for button events */
    button_evt_queue = xQueueCreate(10, sizeof(button_config_t));
    if (button_evt_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create button event queue");
        return false;
    }

    /* Create button detection task */
    BaseType_t task_ret = xTaskCreate(
        button_detection_task,
        "button_detect",
        4096,
        NULL,
        10,
        NULL
    );
    
    if (task_ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create button detection task");
        return false;
    }

    /* Install GPIO ISR service (only if not already installed) */
    ret = gpio_install_isr_service(ESP_INTR_FLAG_DEFAULT);
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "Failed to install GPIO ISR service: %s", esp_err_to_name(ret));
        return false;
    } else if (ret == ESP_ERR_INVALID_STATE) {
        ESP_LOGI(TAG, "GPIO ISR service already installed (OK)");
    }

    /* Register ISR handler for each button */
    for (int i = 0; i < count; i++) {
        ret = gpio_isr_handler_add(buttons[i].gpio_num, button_isr_handler, &buttons[i]);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to add ISR handler for GPIO %d: %s", 
                     buttons[i].gpio_num, esp_err_to_name(ret));
            return false;
        }
    }

    ESP_LOGI(TAG, "Button driver GPIO initialization complete");
    return true;
}

bool button_driver_init(button_config_t *buttons, uint8_t count, button_callback_t callback)
{
    if (buttons == NULL || count == 0) {
        ESP_LOGE(TAG, "Invalid parameters");
        return false;
    }

    button_callback = callback;  // Can be NULL initially and set later

    if (!button_driver_gpio_init(buttons, count)) {
        ESP_LOGE(TAG, "Button driver initialization failed");
        return false;
    }

    ESP_LOGI(TAG, "Button driver initialized successfully with %d buttons", count);
    return true;
}
