/*
 * Button Driver for ESP32-H2 Remote Control
 * 
 * Handles GPIO button inputs with debouncing and interrupt-based detection
 */

#pragma once

#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/* GPIO pin assignments for buttons */
#define BUTTON_GPIO_1    GPIO_NUM_0
#define BUTTON_GPIO_2    GPIO_NUM_1
#define BUTTON_GPIO_3    GPIO_NUM_2

/* Button configuration */
#define GPIO_INPUT_LEVEL_PRESSED  0  /* Active-low: 0 when button pressed (connected to ground) */
#define ESP_INTR_FLAG_DEFAULT     0

/* Button state machine */
typedef enum {
    BUTTON_IDLE,
    BUTTON_PRESS_DETECTED,
    BUTTON_PRESSED,
    BUTTON_RELEASE_DETECTED,
} button_state_t;

/* Button identifiers */
typedef enum {
    BUTTON_1 = 1,
    BUTTON_2 = 2,
    BUTTON_3 = 3,
} button_id_t;

/* Button function pair structure */
typedef struct {
    uint32_t gpio_num;
    button_id_t button_id;
} button_config_t;

/* Callback function type */
typedef void (*button_callback_t)(button_id_t button_id);

/**
 * @brief Initialize button driver with GPIO configuration and callback
 *
 * @param buttons       Array of button configurations
 * @param button_count  Number of buttons in the array
 * @param callback      Callback function called when button is pressed
 * @return true if initialization successful, false otherwise
 */
bool button_driver_init(button_config_t *buttons, uint8_t button_count, button_callback_t callback);

#ifdef __cplusplus
}
#endif
