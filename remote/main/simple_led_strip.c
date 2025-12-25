/*
 * Simple Software WS2812 RGB LED Driver
 * 
 * Uses bit-banging instead of RMT to avoid conflicts with Zigbee
 */

#include "simple_led_strip.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "esp_log.h"

static const char *TAG = "SIMPLE_LED";

#define WS2812_T0H_NS 350
#define WS2812_T0L_NS 900
#define WS2812_T1H_NS 900
#define WS2812_T1L_NS 350

static inline void delay_ns(uint32_t ns)
{
    /* Approximate delay for ESP32-H2 running at 96MHz */
    /* Each loop iteration is ~10ns, so divide by 10 */
    uint32_t cycles = (ns * 96) / 1000;
    for (uint32_t i = 0; i < cycles / 10; i++) {
        __asm__ __volatile__("nop");
    }
}

static void send_byte(gpio_num_t gpio, uint8_t byte)
{
    for (int i = 7; i >= 0; i--) {
        if (byte & (1 << i)) {
            /* Send '1' bit */
            gpio_set_level(gpio, 1);
            delay_ns(WS2812_T1H_NS);
            gpio_set_level(gpio, 0);
            delay_ns(WS2812_T1L_NS);
        } else {
            /* Send '0' bit */
            gpio_set_level(gpio, 1);
            delay_ns(WS2812_T0H_NS);
            gpio_set_level(gpio, 0);
            delay_ns(WS2812_T0L_NS);
        }
    }
}

void simple_led_strip_init(gpio_num_t gpio)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << gpio),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    gpio_set_level(gpio, 0);
    ESP_LOGI(TAG, "Simple LED strip initialized on GPIO %d", gpio);
}

void simple_led_strip_set_pixel(gpio_num_t gpio, uint8_t r, uint8_t g, uint8_t b)
{
    /* Disable interrupts for timing accuracy */
    portDISABLE_INTERRUPTS();
    
    /* WS2812 expects GRB order */
    send_byte(gpio, g);
    send_byte(gpio, r);
    send_byte(gpio, b);
    
    portENABLE_INTERRUPTS();
    
    /* Reset time (>50us) */
    esp_rom_delay_us(60);
}
