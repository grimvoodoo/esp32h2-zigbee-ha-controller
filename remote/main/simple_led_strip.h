/*
 * Simple Software WS2812 RGB LED Driver Header
 */

#pragma once

#include "driver/gpio.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize simple LED strip
 * @param gpio GPIO number for LED data line
 */
void simple_led_strip_init(gpio_num_t gpio);

/**
 * @brief Set pixel color (single LED)
 * @param gpio GPIO number
 * @param r Red value (0-255)
 * @param g Green value (0-255) 
 * @param b Blue value (0-255)
 */
void simple_led_strip_set_pixel(gpio_num_t gpio, uint8_t r, uint8_t g, uint8_t b);

#ifdef __cplusplus
}
#endif
