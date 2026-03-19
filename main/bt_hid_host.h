/**
 * @file bt_hid_host.h
 * @brief Bluetooth HID Host — scan, pair, receive HID reports; feed into gamepad state.
 */
#ifndef BT_HID_HOST_H
#define BT_HID_HOST_H

#include "gamepad_state.h"
#include "hid_map.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BT_MAX_PLAYERS 4

/** Callback when HID report is received and state updated. */
typedef void (*bt_hid_report_cb_t)(int player_index, const gamepad_state_t *state, void *arg);

/**
 * @brief Initialize Bluetooth and HID host (call after NVS/BT stack init).
 */
bool bt_hid_host_init(void);

/**
 * @brief Deinitialize (e.g. when entering config mode — disable BT to reduce WiFi coexistence issues).
 */
void bt_hid_host_deinit(void);

/**
 * @brief Start scanning for HID devices; results reported via callback or stored for web UI.
 */
void bt_hid_host_scan_start(void);
void bt_hid_host_scan_stop(void);

/**
 * @brief Connect to a device by BD address (e.g. from NVS or web scan).
 */
bool bt_hid_host_connect(const uint8_t *bd_addr);

/**
 * @brief Disconnect current HID device.
 */
void bt_hid_host_disconnect(void);

/**
 * @brief Register callback for each HID report (called from BT task context).
 */
void bt_hid_host_set_report_callback(bt_hid_report_cb_t cb, void *arg);

/**
 * @brief Get current normalized gamepad states (thread-safe).
 */
void bt_hid_host_get_states(gamepad_state_t out_states[BT_MAX_PLAYERS]);

/**
 * @brief Set HID mapper (e.g. after loading remap from NVS).
 */
void bt_hid_host_set_hid_map(hid_map_t *map);

#ifdef __cplusplus
}
#endif

#endif /* BT_HID_HOST_H */
