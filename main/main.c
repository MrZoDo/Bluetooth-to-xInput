/**
 * @file main.c
 * @brief ESP32-S3 Bluetooth-to-USB X-Input bridge — app entry and task orchestration.
 *
 * Normal mode: USB X-Input device + BT HID Host; no WiFi (coexistence).
 * Config mode: SoftAP + Captive Portal + Web UI (first boot or BOOT long press).
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "driver/gpio.h"

#include "board_io.h"
#include "nvs_config.h"
#include "gamepad_state.h"
#include "hid_map.h"
#include "usb_xinput.h"
#include "bt_hid_host.h"
#include "web_config.h"
#include "watchdog.h"

#include "esp_bt_main.h"
#include "esp_bt_device.h"
#include "esp_bt.h"
#include "tinyusb.h"
#include "tusb.h"

static const char *TAG = "main";

#define USB_TASK_PRIO    (configMAX_PRIORITIES - 2)
#define BT_TASK_PRIO     (configMAX_PRIORITIES - 3)
#define MODE_TASK_PRIO   1

static bool s_config_mode = false;
static hid_map_t *s_hid_map = NULL;

static void usb_task(void *arg)
{
    (void)arg;
    watchdog_subscribe_current_task();
    gamepad_state_t states[BT_MAX_PLAYERS];
    bool any_was_connected = false;
    for (;;) {
        watchdog_feed();
        tud_task();
        
        bt_hid_host_get_states(states);
        bool any_connected = false;
        
        for (int i = 0; i < BT_MAX_PLAYERS; i++) {
            if (usb_xinput_connected(i)) {
                any_connected = true;
                usb_xinput_send_report(i, &states[i]);
            }
        }
        
        if (any_connected) {
            any_was_connected = true;
        } else if (any_was_connected) {
            any_was_connected = false;
            watchdog_notify_usb_disconnect();
        }
        
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

/**
 * @brief Medium-priority BT task: feed watchdog; optional reconnect / housekeeping.
 */
static void bt_task(void *arg)
{
    (void)arg;
    watchdog_subscribe_current_task();
    for (;;) {
        watchdog_feed();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/**
 * @brief Low-priority mode task: check BOOT long press to enter config mode.
 */
static void mode_task(void *arg)
{
    (void)arg;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(200));
        if (s_config_mode) continue;
        if (board_io_check_config_trigger()) {
            s_config_mode = true;
            bt_hid_host_deinit();
            if (web_config_start()) {
                nvs_config_set_configured();
                ESP_LOGI(TAG, "Config mode active — connect to %s", WEB_AP_SSID);
            } else {
                s_config_mode = false;
                bt_hid_host_init();
            }
        }
    }
}

/**
 * @brief Run in Config Mode only: AP + Web; no USB polling, BT optional.
 */
static void run_config_mode(void)
{
    s_config_mode = true;
    if (!web_config_start()) {
        ESP_LOGE(TAG, "Failed to start config mode");
        s_config_mode = false;
        return;
    }
    nvs_config_set_configured();
    ESP_LOGI(TAG, "Config mode. Connect to %s, open http://" WEB_MDNS_HOST ".local", WEB_AP_SSID);
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        if (watchdog_usb_recovery_pending()) watchdog_usb_recovery_done();
    }
}

/**
 * @brief Run Normal Mode: BT + USB tasks; WiFi off.
 */
static void run_normal_mode(void)
{
    gamepad_remap_table_t remap;
    int ctrl_type = 0;
    nvs_config_load_remap(&remap, &ctrl_type);
    s_hid_map = hid_map_create((hid_controller_type_t)ctrl_type);
    if (s_hid_map)
        hid_map_set_remap(s_hid_map, &remap);
    bt_hid_host_set_hid_map(s_hid_map);
    bt_hid_host_init();

    uint8_t paired[NVS_MAX_PAIRED_DEVICES][NVS_BD_ADDR_LEN];
    int n = nvs_config_load_paired(paired, NVS_MAX_PAIRED_DEVICES);
    int to_connect = (n > BT_MAX_PLAYERS) ? BT_MAX_PLAYERS : n;
    for (int i = 0; i < to_connect; i++) {
        bt_hid_host_connect(paired[i]);
    }

    xTaskCreate(usb_task, "usb", 4096, NULL, USB_TASK_PRIO, NULL);
    xTaskCreate(bt_task, "bt", 3072, NULL, BT_TASK_PRIO, NULL);
    xTaskCreate(mode_task, "mode", 2048, NULL, MODE_TASK_PRIO, NULL);

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        if (watchdog_usb_recovery_pending()) {
            /* Optional: re-init TinyUSB here if needed */
            watchdog_usb_recovery_done();
        }
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "ESP32-S3 X-Input Bridge");

    board_io_init();
    
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    if (!nvs_config_init()) {
        ESP_LOGE(TAG, "NVS init failed");
        return;
    }

    /* First boot: enter config mode. Otherwise start Bluetooth + USB and run normal mode. */
    if (nvs_config_is_first_boot()) {
        run_config_mode();
        return;
    }

    /* Initialize Bluedroid (required before HID host). */
    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    if (esp_bt_controller_init(&bt_cfg) != ESP_OK) {
        ESP_LOGE(TAG, "BT controller init failed");
        return;
    }
    if (esp_bt_controller_enable(ESP_BT_MODE_BLE) != ESP_OK) {
        ESP_LOGE(TAG, "BT controller enable failed");
        return;
    }
    if (esp_bluedroid_init() != ESP_OK || esp_bluedroid_enable() != ESP_OK) {
        ESP_LOGE(TAG, "Bluedroid init failed");
        return;
    }

    /* TinyUSB device (X-Input) — native USB on GPIO 19/20. */
    tinyusb_config_t tusb_cfg = {
        .task = {
            .size = 4096,
            .priority = 5,
            .xCoreID = 0,
        }
    };
    if (tinyusb_driver_install(&tusb_cfg) != ESP_OK) {
        ESP_LOGE(TAG, "TinyUSB install failed");
        return;
    }
    usb_xinput_init();

    run_normal_mode();
}
