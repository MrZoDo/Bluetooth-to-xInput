/**
 * @file gamepad_state.h
 * @brief Normalized gamepad state (BlueRetro-style) for mapping to X-Input.
 *
 * Single internal representation of buttons and axes; filled by HID parser
 * and consumed by USB X-Input output. Allows remapping at this layer.
 */
#ifndef GAMEPAD_STATE_H
#define GAMEPAD_STATE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Maximum number of remappable logical buttons (for NVS/UI). */
#define GAMEPAD_BUTTON_COUNT 16

/** Logical button indices (used for remapping). */
typedef enum {
    GAMEPAD_BTN_A = 0,
    GAMEPAD_BTN_B,
    GAMEPAD_BTN_X,
    GAMEPAD_BTN_Y,
    GAMEPAD_BTN_LB,
    GAMEPAD_BTN_RB,
    GAMEPAD_BTN_BACK,
    GAMEPAD_BTN_START,
    GAMEPAD_BTN_LS,
    GAMEPAD_BTN_RS,
    GAMEPAD_BTN_DPAD_UP,
    GAMEPAD_BTN_DPAD_DOWN,
    GAMEPAD_BTN_DPAD_LEFT,
    GAMEPAD_BTN_DPAD_RIGHT,
    GAMEPAD_BTN_GUIDE,  /* Xbox/PS button */
    GAMEPAD_BTN_COUNT
} gamepad_button_id_t;

/** Normalized axis indices. */
typedef enum {
    GAMEPAD_AXIS_LX,
    GAMEPAD_AXIS_LY,
    GAMEPAD_AXIS_RX,
    GAMEPAD_AXIS_RY,
    GAMEPAD_AXIS_LT,
    GAMEPAD_AXIS_RT,
    GAMEPAD_AXIS_COUNT
} gamepad_axis_id_t;

/** Axis value: -32768..32767 for sticks, 0..32767 for triggers (or 0..255 for X-Input). */
typedef int16_t gamepad_axis_t;

/**
 * @brief Normalized gamepad state (buttons + axes).
 *
 * Filled by hid_map from HID reports; consumed by usb_xinput to build 20-byte report.
 */
typedef struct {
    uint32_t buttons;           /**< Bitmask of gamepad_button_id_t (LSB = first button). */
    gamepad_axis_t axes[GAMEPAD_AXIS_COUNT];
    bool updated;               /**< True if state changed since last read. */
} gamepad_state_t;

/**
 * @brief Remap: logical button id -> source (HID usage or another logical id).
 * Stored in NVS; applied in hid_map when building gamepad_state.
 */
typedef struct {
    uint8_t src_usage_page;
    uint8_t src_usage;
    uint8_t src_axis;   /* 0xff = button; else axis index for digital conversion */
    uint8_t reserved;
} gamepad_remap_entry_t;

/** Full remap table (one per logical button). */
typedef struct {
    gamepad_remap_entry_t map[GAMEPAD_BUTTON_COUNT];
} gamepad_remap_table_t;

void gamepad_state_clear(gamepad_state_t *state);
void gamepad_state_set_button(gamepad_state_t *state, gamepad_button_id_t btn, bool pressed);
void gamepad_state_set_axis(gamepad_state_t *state, gamepad_axis_id_t axis, gamepad_axis_t value);
bool gamepad_state_get_button(const gamepad_state_t *state, gamepad_button_id_t btn);
gamepad_axis_t gamepad_state_get_axis(const gamepad_state_t *state, gamepad_axis_id_t axis);

#ifdef __cplusplus
}
#endif

#endif /* GAMEPAD_STATE_H */
