/**
 * @file usb_xinput.h
 * @brief X-Input (Xbox 360) USB device over TinyUSB — wired output for LG TV.
 *
 * VID 0x045E, PID 0x028E; 20-byte report format. Uses native USB OTG on ESP32-S3 (GPIO 19/20).
 */
#ifndef USB_XINPUT_H
#define USB_XINPUT_H

#include "gamepad_state.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** X-Input report size (wired controller). */
#define XINPUT_REPORT_SIZE 20

/**
 * @brief Initialize TinyUSB X-Input device (call once after USB peripheral init).
 * @return true on success.
 */
bool usb_xinput_init(void);

/**
 * @brief Send current gamepad state as 20-byte X-Input report to specific player slot.
 * @param player_index 0 to 3
 * @param state Normalized state (from hid_map).
 * @return true if report was sent (or queued).
 */
bool usb_xinput_send_report(uint8_t player_index, const gamepad_state_t *state);

/**
 * @brief Check if USB is connected and player interface is mounted.
 * @param player_index 0 to 3
 */
bool usb_xinput_connected(uint8_t player_index);

/**
 * @brief Deinitialize / disconnect (e.g. for recovery).
 */
void usb_xinput_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* USB_XINPUT_H */
