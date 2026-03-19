/**
 * @file bt_hid_host.c
 * @brief Bluetooth HID Host — BLE GATT; forwards HID reports to hid_map and exposes state.
 */
#include "bt_hid_host.h"
#include "esp_bt_main.h"
#include "esp_bt_device.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "esp_gatt_defs.h"
#include "esp_hidh.h"
#include "esp_hidh_gattc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <string.h>

static const char *TAG = "bt_hid";

static hid_map_t *s_hid_map = NULL;
static gamepad_state_t s_gamepad_states[BT_MAX_PLAYERS];
static SemaphoreHandle_t s_state_mux = NULL;
static bt_hid_report_cb_t s_report_cb = NULL;
static void *s_report_cb_arg = NULL;
static bool s_connected[BT_MAX_PLAYERS] = {false};
static uint8_t s_connected_bda[BT_MAX_PLAYERS][6] = {0};
static esp_hidh_dev_t *s_connected_dev[BT_MAX_PLAYERS] = {NULL};

static int find_slot_by_dev(esp_hidh_dev_t *dev) {
    for (int i = 0; i < BT_MAX_PLAYERS; i++) {
        if (s_connected[i] && s_connected_dev[i] == dev) return i;
    }
    return -1;
}

static int get_free_slot(void) {
    for (int i = 0; i < BT_MAX_PLAYERS; i++) {
        if (!s_connected[i]) return i;
    }
    return -1;
}

static void hidh_cb(void *handler_args, esp_event_base_t base, int32_t id, void *event_data)
{
    esp_hidh_event_t event = (esp_hidh_event_t)id;
    esp_hidh_event_data_t *param = (esp_hidh_event_data_t *)event_data;

    switch (event) {
    case ESP_HIDH_OPEN_EVENT: {
        if (param->open.status == ESP_OK) {
            int slot = get_free_slot();
            const uint8_t *bda = esp_hidh_dev_bda_get(param->open.dev);
            if (slot >= 0 && bda) {
                s_connected[slot] = true;
                s_connected_dev[slot] = param->open.dev;
                memcpy(s_connected_bda[slot], bda, 6);
                ESP_LOGI(TAG, "HID opened slot %d " "%02x:%02x:%02x:%02x:%02x:%02x",
                         slot, bda[0], bda[1], bda[2], bda[3], bda[4], bda[5]);
            } else {
                ESP_LOGW(TAG, "HID full, rejecting connection.");
                esp_hidh_dev_close(param->open.dev);
            }
        } else {
            ESP_LOGW(TAG, "HID open failed!");
        }
        break;
    }
    case ESP_HIDH_CLOSE_EVENT: {
        int slot = find_slot_by_dev(param->close.dev);
        if (slot >= 0) {
            s_connected[slot] = false;
            s_connected_dev[slot] = NULL;
            memset(s_connected_bda[slot], 0, 6);
            ESP_LOGI(TAG, "HID closed slot %d", slot);
        }
        break;
    }
    case ESP_HIDH_INPUT_EVENT: {
        if (!param->input.data || param->input.length == 0) break;
        int slot = find_slot_by_dev(param->input.dev);
        if (slot < 0) break;

        if (s_state_mux && xSemaphoreTake(s_state_mux, pdMS_TO_TICKS(10)) == pdTRUE) {
            if (s_hid_map) {
                gamepad_state_t st;
                hid_map_report_to_state(s_hid_map, param->input.data, param->input.length, &st);
                memcpy(&s_gamepad_states[slot], &st, sizeof(gamepad_state_t));
            }
            xSemaphoreGive(s_state_mux);
            if (s_report_cb)
                s_report_cb(slot, &s_gamepad_states[slot], s_report_cb_arg);
        }
        break;
    }
    case ESP_HIDH_BATTERY_EVENT: {
        const uint8_t *bda = esp_hidh_dev_bda_get(param->battery.dev);
        if (bda) {
            ESP_LOGI(TAG, "BATTERY: %d%%", param->battery.level);
        }
        break;
    }
    default:
        break;
    }
}

bool bt_hid_host_init(void)
{
    if (s_state_mux == NULL)
        s_state_mux = xSemaphoreCreateMutex();
    if (s_state_mux == NULL) return false;
    for (int i = 0; i < BT_MAX_PLAYERS; i++) {
        gamepad_state_clear(&s_gamepad_states[i]);
    }

    esp_err_t err = esp_ble_gattc_register_callback(esp_hidh_gattc_event_handler);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_ble_gattc_register_callback failed %d", err);
        return false;
    }

    esp_hidh_config_t config = {
        .callback = hidh_cb,
        .event_stack_size = 4096,
        .callback_arg = NULL,
    };
    err = esp_hidh_init(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_hidh_init failed %d", err);
        return false;
    }
    ESP_LOGI(TAG, "BLE HID host init OK");
    return true;
}

void bt_hid_host_deinit(void)
{
    esp_hidh_deinit();
    if (s_state_mux) {
        vSemaphoreDelete(s_state_mux);
        s_state_mux = NULL;
    }
}

void bt_hid_host_scan_start(void)
{
    /* Handled by web_config/front end directly if needed */
}

void bt_hid_host_scan_stop(void)
{
}

bool bt_hid_host_connect(const uint8_t *bd_addr)
{
    if (!bd_addr) return false;
    /* Try public address first, then random. This is asynchronous. */
    esp_hidh_dev_t *dev = esp_hidh_dev_open(bd_addr, ESP_HID_TRANSPORT_BLE, BLE_ADDR_TYPE_PUBLIC);
    if (!dev) {
        dev = esp_hidh_dev_open(bd_addr, ESP_HID_TRANSPORT_BLE, BLE_ADDR_TYPE_RANDOM);
    }
    return (dev != NULL);
}

void bt_hid_host_disconnect(void)
{
    for (int i = 0; i < BT_MAX_PLAYERS; i++) {
        if (s_connected[i] && s_connected_dev[i]) {
            esp_hidh_dev_close(s_connected_dev[i]);
        }
    }
}

void bt_hid_host_set_report_callback(bt_hid_report_cb_t cb, void *arg)
{
    s_report_cb = cb;
    s_report_cb_arg = arg;
}

void bt_hid_host_get_states(gamepad_state_t out_states[BT_MAX_PLAYERS])
{
    if (!out_states || !s_state_mux) return;
    if (xSemaphoreTake(s_state_mux, pdMS_TO_TICKS(20)) == pdTRUE) {
        memcpy(out_states, s_gamepad_states, sizeof(gamepad_state_t) * BT_MAX_PLAYERS);
        xSemaphoreGive(s_state_mux);
    }
}

void bt_hid_host_set_hid_map(hid_map_t *map)
{
    s_hid_map = map;
}
