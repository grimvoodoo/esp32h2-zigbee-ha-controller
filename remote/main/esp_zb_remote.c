/*
 * ESP32-H2 Zigbee Remote Control
 * 
 * A 3-button remote control with status LED for Home Assistant
 * - 3 buttons send on/off commands to Home Assistant (endpoints 11, 12, 13)
 * - 1 LED can be controlled from Home Assistant (endpoint 10)
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_check.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "ha/esp_zigbee_ha_standard.h"
#include "zcl_utility.h"
#include "esp_zb_light.h"
#include "button_driver.h"

#if !defined ZB_ED_ROLE
#error Define ZB_ED_ROLE in idf.py menuconfig to compile remote control (End Device) source code.
#endif

static const char *TAG = "ESP_ZB_REMOTE";

/* Endpoint definitions */
#define LED_ENDPOINT        10    // Controllable LED
#define BUTTON_1_ENDPOINT   11    // Button 1
#define BUTTON_2_ENDPOINT   12    // Button 2  
#define BUTTON_3_ENDPOINT   13    // Button 3

/* Manufacturer info */
#define REMOTE_MANUFACTURER_NAME "\x09""ESPRESSIF"
#define REMOTE_MODEL_IDENTIFIER  "\x0D""ESP32H2_REMOTE"

/* Button configurations */
static button_config_t remote_buttons[] = {
    {.gpio_num = BUTTON_GPIO_1, .button_id = BUTTON_1},
    {.gpio_num = BUTTON_GPIO_2, .button_id = BUTTON_2},
    {.gpio_num = BUTTON_GPIO_3, .button_id = BUTTON_3},
};

/********************* Zigbee Functions *********************/

static esp_err_t deferred_driver_init(void)
{
    /* Initialize LED driver */
    light_driver_init(LIGHT_DEFAULT_OFF);
    ESP_LOGI(TAG, "LED driver initialized");
    
    /* Initialize button driver */
    bool button_init = button_driver_init(
        remote_buttons,
        sizeof(remote_buttons) / sizeof(remote_buttons[0]),
        NULL  // We'll set the callback after Zigbee is ready
    );
    
    ESP_RETURN_ON_FALSE(button_init, ESP_FAIL, TAG, "Failed to initialize button driver");
    ESP_LOGI(TAG, "Button driver initialized");
    
    return ESP_OK;
}

/**
 * @brief Send on/off toggle command for a specific button endpoint
 */
static void send_button_command(uint8_t endpoint, button_id_t button_id)
{
    esp_zb_zcl_on_off_cmd_t cmd_req;
    cmd_req.zcl_basic_cmd.src_endpoint = endpoint;
    cmd_req.address_mode = ESP_ZB_APS_ADDR_MODE_DST_ADDR_ENDP_NOT_PRESENT;
    cmd_req.on_off_cmd_id = ESP_ZB_ZCL_CMD_ON_OFF_TOGGLE_ID;
    
    esp_zb_lock_acquire(portMAX_DELAY);
    esp_err_t err = esp_zb_zcl_on_off_cmd_req(&cmd_req);
    esp_zb_lock_release();
    
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Button %d pressed - sent toggle command from endpoint %d", button_id, endpoint);
    } else {
        ESP_LOGW(TAG, "Button %d pressed - failed to send command: %s", button_id, esp_err_to_name(err));
    }
}

/**
 * @brief Button press callback - called when any button is pressed
 */
static void button_press_callback(button_id_t button_id)
{
    ESP_LOGI(TAG, "==========================================");
    ESP_LOGI(TAG, "  BUTTON %d PRESSED!", button_id);
    ESP_LOGI(TAG, "==========================================");
    
    uint8_t endpoint = 0;
    switch (button_id) {
        case BUTTON_1:
            endpoint = BUTTON_1_ENDPOINT;
            break;
        case BUTTON_2:
            endpoint = BUTTON_2_ENDPOINT;
            break;
        case BUTTON_3:
            endpoint = BUTTON_3_ENDPOINT;
            break;
        default:
            ESP_LOGW(TAG, "Unknown button ID: %d", button_id);
            return;
    }
    
    send_button_command(endpoint, button_id);
}

/**
 * @brief Register button callback after Zigbee is initialized
 */
static void register_button_callback(void)
{
    // We need to set the callback after init
    extern button_callback_t button_callback;
    button_callback = button_press_callback;
    ESP_LOGI(TAG, "Button callback registered");
}

static void bdb_start_top_level_commissioning_cb(uint8_t mode_mask)
{
    ESP_RETURN_ON_FALSE(esp_zb_bdb_start_top_level_commissioning(mode_mask) == ESP_OK, , 
                        TAG, "Failed to start Zigbee commissioning");
}

void esp_zb_app_signal_handler(esp_zb_app_signal_t *signal_struct)
{
    uint32_t *p_sg_p = signal_struct->p_app_signal;
    esp_err_t err_status = signal_struct->esp_err_status;
    esp_zb_app_signal_type_t sig_type = *p_sg_p;
    
    switch (sig_type) {
    case ESP_ZB_ZDO_SIGNAL_SKIP_STARTUP:
        ESP_LOGI(TAG, "Initialize Zigbee stack");
        esp_zb_bdb_start_top_level_commissioning(ESP_ZB_BDB_MODE_INITIALIZATION);
        break;
        
    case ESP_ZB_BDB_SIGNAL_DEVICE_FIRST_START:
    case ESP_ZB_BDB_SIGNAL_DEVICE_REBOOT:
        if (err_status == ESP_OK) {
            ESP_LOGI(TAG, "Deferred driver initialization %s", 
                     deferred_driver_init() ? "failed" : "successful");
            ESP_LOGI(TAG, "Device started up in %s factory-reset mode", 
                     esp_zb_bdb_is_factory_new() ? "" : "non");
            
            if (esp_zb_bdb_is_factory_new()) {
                ESP_LOGI(TAG, "Start network steering");
                esp_zb_bdb_start_top_level_commissioning(ESP_ZB_BDB_MODE_NETWORK_STEERING);
            } else {
                ESP_LOGI(TAG, "Device rebooted - rejoining network");
                esp_zb_bdb_start_top_level_commissioning(ESP_ZB_BDB_MODE_NETWORK_STEERING);
            }
            
            /* Register button callback now that Zigbee is ready */
            register_button_callback();
        } else {
            ESP_LOGW(TAG, "Failed to initialize Zigbee stack (status: %s)", esp_err_to_name(err_status));
        }
        break;
        
    case ESP_ZB_BDB_SIGNAL_STEERING:
        if (err_status == ESP_OK) {
            esp_zb_ieee_addr_t extended_pan_id;
            esp_zb_get_extended_pan_id(extended_pan_id);
            ESP_LOGI(TAG, "Joined network successfully!");
            ESP_LOGI(TAG, "  Extended PAN ID: %02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x",
                     extended_pan_id[7], extended_pan_id[6], extended_pan_id[5], extended_pan_id[4],
                     extended_pan_id[3], extended_pan_id[2], extended_pan_id[1], extended_pan_id[0]);
            ESP_LOGI(TAG, "  PAN ID: 0x%04hx", esp_zb_get_pan_id());
            ESP_LOGI(TAG, "  Channel: %d", esp_zb_get_current_channel());
            ESP_LOGI(TAG, "  Short Address: 0x%04hx", esp_zb_get_short_address());
            ESP_LOGI(TAG, "");
            ESP_LOGI(TAG, "Remote control ready! Press buttons to control Home Assistant");
            ESP_LOGI(TAG, "  - Button 1 (GPIO 4) -> Endpoint 11");
            ESP_LOGI(TAG, "  - Button 2 (GPIO 5) -> Endpoint 12");
            ESP_LOGI(TAG, "  - Button 3 (GPIO 8) -> Endpoint 13");
            ESP_LOGI(TAG, "  - Status LED (GPIO 8) <- Endpoint 10 (controllable from HA)");
        } else {
            ESP_LOGI(TAG, "Network steering not successful (status: %s)", esp_err_to_name(err_status));
            esp_zb_scheduler_alarm((esp_zb_callback_t)bdb_start_top_level_commissioning_cb, 
                                   ESP_ZB_BDB_MODE_NETWORK_STEERING, 1000);
        }
        break;
        
    default:
        ESP_LOGI(TAG, "ZDO signal: %s (0x%x), status: %s", 
                 esp_zb_zdo_signal_to_string(sig_type), sig_type, esp_err_to_name(err_status));
        break;
    }
}

/**
 * @brief Handle Zigbee attribute changes (for LED control from HA)
 */
static esp_err_t zb_attribute_handler(const esp_zb_zcl_set_attr_value_message_t *message)
{
    esp_err_t ret = ESP_OK;
    bool led_state = false;
    
    ESP_RETURN_ON_FALSE(message, ESP_FAIL, TAG, "Empty message");
    ESP_RETURN_ON_FALSE(message->info.status == ESP_ZB_ZCL_STATUS_SUCCESS, 
                        ESP_ERR_INVALID_ARG, TAG, "Received message: error status(%d)", 
                        message->info.status);
    
    ESP_LOGI(TAG, "Received Zigbee message: endpoint(%d), cluster(0x%x), attribute(0x%x)",
             message->info.dst_endpoint, message->info.cluster, message->attribute.id);
    
    /* Handle LED endpoint */
    if (message->info.dst_endpoint == LED_ENDPOINT) {
        if (message->info.cluster == ESP_ZB_ZCL_CLUSTER_ID_ON_OFF) {
            if (message->attribute.id == ESP_ZB_ZCL_ATTR_ON_OFF_ON_OFF_ID && 
                message->attribute.data.type == ESP_ZB_ZCL_ATTR_TYPE_BOOL) {
                led_state = message->attribute.data.value ? 
                           *(bool *)message->attribute.data.value : led_state;
                ESP_LOGI(TAG, "Status LED set to %s by Home Assistant", led_state ? "ON" : "OFF");
                light_driver_set_power(led_state);
            }
        }
    }
    
    return ret;
}

static esp_err_t zb_action_handler(esp_zb_core_action_callback_id_t callback_id, const void *message)
{
    esp_err_t ret = ESP_OK;
    switch (callback_id) {
    case ESP_ZB_CORE_SET_ATTR_VALUE_CB_ID:
        ret = zb_attribute_handler((esp_zb_zcl_set_attr_value_message_t *)message);
        break;
    default:
        ESP_LOGW(TAG, "Receive Zigbee action(0x%x) callback", callback_id);
        break;
    }
    return ret;
}

static void esp_zb_task(void *pvParameters)
{
    /* Initialize Zigbee stack as End Device */
    esp_zb_cfg_t zb_nwk_cfg = ESP_ZB_ZED_CONFIG();
    esp_zb_init(&zb_nwk_cfg);
    
    /* Create endpoint list starting with LED endpoint */
    esp_zb_on_off_light_cfg_t led_cfg = ESP_ZB_DEFAULT_ON_OFF_LIGHT_CONFIG();
    esp_zb_ep_list_t *ep_list = esp_zb_on_off_light_ep_create(LED_ENDPOINT, &led_cfg);
    ESP_LOGI(TAG, "Created LED endpoint %d", LED_ENDPOINT);
    
    /* Add Button 1 endpoint (on/off switch) */
    esp_zb_on_off_switch_cfg_t button1_cfg = ESP_ZB_DEFAULT_ON_OFF_SWITCH_CONFIG();
    esp_zb_cluster_list_t *button1_clusters = esp_zb_on_off_switch_clusters_create(&button1_cfg);
    esp_zb_endpoint_config_t button1_ep_config = {
        .endpoint = BUTTON_1_ENDPOINT,
        .app_profile_id = ESP_ZB_AF_HA_PROFILE_ID,
        .app_device_id = ESP_ZB_HA_ON_OFF_SWITCH_DEVICE_ID,
        .app_device_version = 0,
    };
    esp_zb_ep_list_add_ep(ep_list, button1_clusters, button1_ep_config);
    ESP_LOGI(TAG, "Created Button 1 endpoint %d", BUTTON_1_ENDPOINT);
    
    /* Add Button 2 endpoint (on/off switch) */
    esp_zb_on_off_switch_cfg_t button2_cfg = ESP_ZB_DEFAULT_ON_OFF_SWITCH_CONFIG();
    esp_zb_cluster_list_t *button2_clusters = esp_zb_on_off_switch_clusters_create(&button2_cfg);
    esp_zb_endpoint_config_t button2_ep_config = {
        .endpoint = BUTTON_2_ENDPOINT,
        .app_profile_id = ESP_ZB_AF_HA_PROFILE_ID,
        .app_device_id = ESP_ZB_HA_ON_OFF_SWITCH_DEVICE_ID,
        .app_device_version = 0,
    };
    esp_zb_ep_list_add_ep(ep_list, button2_clusters, button2_ep_config);
    ESP_LOGI(TAG, "Created Button 2 endpoint %d", BUTTON_2_ENDPOINT);
    
    /* Add Button 3 endpoint (on/off switch) */
    esp_zb_on_off_switch_cfg_t button3_cfg = ESP_ZB_DEFAULT_ON_OFF_SWITCH_CONFIG();
    esp_zb_cluster_list_t *button3_clusters = esp_zb_on_off_switch_clusters_create(&button3_cfg);
    esp_zb_endpoint_config_t button3_ep_config = {
        .endpoint = BUTTON_3_ENDPOINT,
        .app_profile_id = ESP_ZB_AF_HA_PROFILE_ID,
        .app_device_id = ESP_ZB_HA_ON_OFF_SWITCH_DEVICE_ID,
        .app_device_version = 0,
    };
    esp_zb_ep_list_add_ep(ep_list, button3_clusters, button3_ep_config);
    ESP_LOGI(TAG, "Created Button 3 endpoint %d", BUTTON_3_ENDPOINT);
    
    /* Add manufacturer info to all endpoints */
    zcl_basic_manufacturer_info_t info = {
        .manufacturer_name = REMOTE_MANUFACTURER_NAME,
        .model_identifier = REMOTE_MODEL_IDENTIFIER,
    };
    esp_zcl_utility_add_ep_basic_manufacturer_info(ep_list, LED_ENDPOINT, &info);
    esp_zcl_utility_add_ep_basic_manufacturer_info(ep_list, BUTTON_1_ENDPOINT, &info);
    esp_zcl_utility_add_ep_basic_manufacturer_info(ep_list, BUTTON_2_ENDPOINT, &info);
    esp_zcl_utility_add_ep_basic_manufacturer_info(ep_list, BUTTON_3_ENDPOINT, &info);
    
    /* Register device */
    esp_zb_device_register(ep_list);
    esp_zb_core_action_handler_register(zb_action_handler);
    esp_zb_set_primary_network_channel_set(ESP_ZB_PRIMARY_CHANNEL_MASK);
    
    ESP_ERROR_CHECK(esp_zb_start(false));
    esp_zb_stack_main_loop();
}

void app_main(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  ESP32-H2 Zigbee Remote Control");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "");
    
    esp_zb_platform_config_t config = {
        .radio_config = ESP_ZB_DEFAULT_RADIO_CONFIG(),
        .host_config = ESP_ZB_DEFAULT_HOST_CONFIG(),
    };
    
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_zb_platform_config(&config));
    
    xTaskCreate(esp_zb_task, "Zigbee_main", 4096, NULL, 5, NULL);
}
