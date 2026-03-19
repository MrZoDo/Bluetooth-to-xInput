/**
 * @file hid_map.h
 * @brief BlueRetro-style HID report to normalized gamepad state mapping.
 *
 * Parses BT HID input reports and fills gamepad_state_t. Supports default
 * mappings for common controllers (PS5, Switch, Xbox) and NVS remap overrides.
 */
#ifndef HID_MAP_H
#define HID_MAP_H

#include "gamepad_state.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** HID Usage Page (e.g. Generic Desktop 0x01, Button 0x09). */
#define HID_USAGE_PAGE_GEN_DESKTOP  0x01
#define HID_USAGE_PAGE_BUTTON       0x09
#define HID_USAGE_PAGE_GAME         0x05

/** Generic Desktop usages. */
#define HID_USAGE_X  0x30
#define HID_USAGE_Y  0x31
#define HID_USAGE_Z  0x32
#define HID_USAGE_RX 0x33
#define HID_USAGE_RY 0x34
#define HID_USAGE_RZ 0x35
#define HID_USAGE_DPAD 0x39
#define HID_USAGE_HAT 0x39

/** Maximum number of HID items we track per report (buttons + axes). */
#define HID_MAP_MAX_ITEMS 32

/** One HID source: either a button (usage) or an axis (usage + min/max). */
typedef struct {
    uint8_t usage_page;
    uint8_t usage;
    uint8_t report_index;   /* Byte index in report */
    uint8_t bit_index;      /* For buttons: bit in byte; for axes: 0 */
    uint8_t is_axis;        /* 1 = axis, 0 = button */
    int16_t axis_min;
    int16_t axis_max;
    int16_t axis_center;    /* For centering analog sticks */
} hid_map_item_t;

/** Controller type for default mapping. */
typedef enum {
    HID_CTRL_DEFAULT = 0,
    HID_CTRL_PS5,
    HID_CTRL_PS4,
    HID_CTRL_SWITCH,
    HID_CTRL_XBOX_BT,
    HID_CTRL_GENERIC
} hid_controller_type_t;

typedef struct hid_map hid_map_t;

/**
 * @brief Create HID mapper with default mapping for controller type.
 */
hid_map_t *hid_map_create(hid_controller_type_t ctrl_type);

/**
 * @brief Destroy mapper.
 */
void hid_map_destroy(hid_map_t *map);

/**
 * @brief Apply remap table from NVS (overrides default mapping for buttons).
 */
void hid_map_set_remap(hid_map_t *map, const gamepad_remap_table_t *remap);

/**
 * @brief Parse HID report and fill normalized gamepad state.
 * @param map Mapper instance
 * @param report Raw HID report bytes
 * @param len Report length
 * @param state Output normalized state
 */
void hid_map_report_to_state(hid_map_t *map, const uint8_t *report, size_t len, gamepad_state_t *state);

/**
 * @brief Set controller type and reset to default mapping (optionally keep remap).
 */
void hid_map_set_controller_type(hid_map_t *map, hid_controller_type_t ctrl_type);

#ifdef __cplusplus
}
#endif

#endif /* HID_MAP_H */
