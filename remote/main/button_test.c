/*
 * Simple Button Test Application
 * 
 * Tests 3 buttons on GPIO 4, 5, and 8
 * Each button press toggles the LED and prints a message
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "button_driver.h"
#include "light_driver.h"

static const char *TAG = "BUTTON_TEST";

/* LED state */
static bool led_state = false;

/* Button configurations for testing */
static button_config_t test_buttons[] = {
    {.gpio_num = BUTTON_GPIO_1, .button_id = BUTTON_1},
    {.gpio_num = BUTTON_GPIO_2, .button_id = BUTTON_2},
    {.gpio_num = BUTTON_GPIO_3, .button_id = BUTTON_3},
};

/**
 * @brief Callback function called when any button is pressed
 */
static void button_press_callback(button_id_t button_id)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "BUTTON %d WAS PRESSED!", button_id);
    ESP_LOGI(TAG, "========================================");
    
    /* Toggle LED on button press */
    led_state = !led_state;
    light_driver_set_power(led_state);
    
    ESP_LOGI(TAG, "LED turned %s", led_state ? "ON" : "OFF");
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting Button Test Application");
    ESP_LOGI(TAG, "ESP32-H2 Remote Control Button Prototype");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Hardware Configuration:");
    ESP_LOGI(TAG, "  Button 1: GPIO %d -> GND", BUTTON_GPIO_1);
    ESP_LOGI(TAG, "  Button 2: GPIO %d -> GND", BUTTON_GPIO_2);
    ESP_LOGI(TAG, "  Button 3: GPIO %d -> GND", BUTTON_GPIO_3);
    ESP_LOGI(TAG, "  LED:      GPIO 8");
    ESP_LOGI(TAG, "");

    /* Initialize NVS (required for some drivers) */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, "NVS initialized");

    /* Initialize LED driver */
    light_driver_init(false);
    ESP_LOGI(TAG, "LED driver initialized (LED OFF)");

    /* Initialize button driver */
    bool button_init_success = button_driver_init(
        test_buttons,
        sizeof(test_buttons) / sizeof(test_buttons[0]),
        button_press_callback
    );

    if (button_init_success) {
        ESP_LOGI(TAG, "");
        ESP_LOGI(TAG, "Button driver initialized successfully!");
        ESP_LOGI(TAG, "Ready to test - press any button!");
        ESP_LOGI(TAG, "");
    } else {
        ESP_LOGE(TAG, "Button driver initialization FAILED!");
        return;
    }

    /* Main loop - just keep running */
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
