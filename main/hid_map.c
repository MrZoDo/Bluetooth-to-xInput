/**
 * @file hid_map.c
 * @brief HID report to gamepad_state mapping — universal controller support.
 */
#include "hid_map.h"
#include "esp_log.h"
#include <stdlib.h>
#include <string.h>

static const char *TAG __attribute__((unused)) = "hid_map";

struct hid_map {
    hid_controller_type_t ctrl_type;
    hid_map_item_t items[HID_MAP_MAX_ITEMS];
    int num_items;
    gamepad_remap_table_t remap;
    bool remap_active;
};

/* Default: map report bytes to logical buttons/axes by position (generic gamepad).
 * Many BT gamepads use a similar layout: bytes 0-3 buttons, bytes 4-7 axes, etc.
 * We use a simple positional mapping that can be overridden by controller type. */
static void set_default_generic_mapping(hid_map_t *map)
{
    map->num_items = 0;
    /* Buttons: often bytes 2-3 (16 bits). Map bit 0->A, 1->B, 2->X, 3->Y, 4->LB, 5->RB, 6->Back, 7->Start, 8->LS, 9->RS. */
    for (int i = 0; i < 16 && map->num_items < HID_MAP_MAX_ITEMS; i++) {
        map->items[map->num_items].usage_page = HID_USAGE_PAGE_BUTTON;
        map->items[map->num_items].usage = (uint8_t)(i + 1);
        map->items[map->num_items].report_index = 2 + (i / 8);
        map->items[map->num_items].bit_index = (uint8_t)(i % 8);
        map->items[map->num_items].is_axis = 0;
        map->num_items++;
    }
    /* Axes: bytes 4-7 = LX, LY, RX, RY (8-bit each, 128 center). */
    static const struct { uint8_t idx; uint8_t usage; int16_t center; } axes[] = {
        { 4, HID_USAGE_X, 128 },
        { 5, HID_USAGE_Y, 128 },
        { 6, HID_USAGE_RX, 128 },
        { 7, HID_USAGE_RY, 128 },
    };
    for (size_t a = 0; a < sizeof(axes)/sizeof(axes[0]) && map->num_items < HID_MAP_MAX_ITEMS; a++) {
        map->items[map->num_items].usage_page = HID_USAGE_PAGE_GEN_DESKTOP;
        map->items[map->num_items].usage = axes[a].usage;
        map->items[map->num_items].report_index = axes[a].idx;
        map->items[map->num_items].bit_index = 0;
        map->items[map->num_items].is_axis = 1;
        map->items[map->num_items].axis_min = 0;
        map->items[map->num_items].axis_max = 255;
        map->items[map->num_items].axis_center = axes[a].center;
        map->num_items++;
    }
}

/* PS5/PS4: different byte order. We keep one generic and one PS-style; caller can set type. */
static void set_ps_mapping(hid_map_t *map)
{
    set_default_generic_mapping(map);
    /* PS5 report: buttons often at different offsets; adjust report_index if needed. */
    (void)map;
}

/* Logical button order for 16-bit button word: same as X-Input order for simplicity. */
static const gamepad_button_id_t default_btn_order[] = {
    GAMEPAD_BTN_A, GAMEPAD_BTN_B, GAMEPAD_BTN_X, GAMEPAD_BTN_Y,
    GAMEPAD_BTN_LB, GAMEPAD_BTN_RB, GAMEPAD_BTN_BACK, GAMEPAD_BTN_START,
    GAMEPAD_BTN_LS, GAMEPAD_BTN_RS,
    GAMEPAD_BTN_DPAD_UP, GAMEPAD_BTN_DPAD_DOWN, GAMEPAD_BTN_DPAD_LEFT, GAMEPAD_BTN_DPAD_RIGHT,
    GAMEPAD_BTN_GUIDE
};
#define DEFAULT_BTN_COUNT ((int)(sizeof(default_btn_order)/sizeof(default_btn_order[0])))

static gamepad_axis_id_t usage_to_axis(uint8_t usage)
{
    switch (usage) {
        case HID_USAGE_X:  return GAMEPAD_AXIS_LX;
        case HID_USAGE_Y:  return GAMEPAD_AXIS_LY;
        case HID_USAGE_RX: return GAMEPAD_AXIS_RX;
        case HID_USAGE_RY: return GAMEPAD_AXIS_RY;
        case HID_USAGE_Z:  return GAMEPAD_AXIS_LT;
        case HID_USAGE_RZ: return GAMEPAD_AXIS_RT;
        default: return GAMEPAD_AXIS_LX;
    }
}

hid_map_t *hid_map_create(hid_controller_type_t ctrl_type)
{
    hid_map_t *map = calloc(1, sizeof(*map));
    if (!map) return NULL;
    map->ctrl_type = ctrl_type;
    switch (ctrl_type) {
        case HID_CTRL_PS5:
        case HID_CTRL_PS4:
            set_ps_mapping(map);
            break;
        default:
            set_default_generic_mapping(map);
            break;
    }
    return map;
}

void hid_map_destroy(hid_map_t *map)
{
    free(map);
}

void hid_map_set_remap(hid_map_t *map, const gamepad_remap_table_t *remap)
{
    if (!map) return;
    if (remap) {
        memcpy(&map->remap, remap, sizeof(map->remap));
        map->remap_active = true;
    } else {
        map->remap_active = false;
    }
}

void hid_map_report_to_state(hid_map_t *map, const uint8_t *report, size_t len, gamepad_state_t *state)
{
    if (!map || !report || !state || len == 0) return;
    gamepad_state_clear(state);
    for (int i = 0; i < map->num_items; i++) {
        const hid_map_item_t *it = &map->items[i];
        if ((size_t)it->report_index >= len) continue;
        if (it->is_axis) {
            int16_t raw = (int16_t)report[it->report_index];
            int16_t center = it->axis_center;
            int16_t min = it->axis_min, max = it->axis_max;
            /* Normalize to -32768..32767 for sticks; 0..32767 for triggers. */
            int32_t v;
            if (it->usage == HID_USAGE_Z || it->usage == HID_USAGE_RZ) {
                v = (raw * 32767) / (max - min);
                if (v < 0) v = 0;
            } else {
                v = ((int32_t)raw - center) * 32767 / (center > 0 ? center : 1);
                if (v < -32768) v = -32768;
                if (v > 32767) v = 32767;
            }
            gamepad_state_set_axis(state, usage_to_axis(it->usage), (gamepad_axis_t)v);
        } else {
            uint8_t byte = report[it->report_index];
            bool pressed = (byte & (1u << it->bit_index)) != 0;
            int btn_idx = (it->usage >= 1 && it->usage <= DEFAULT_BTN_COUNT) ? (it->usage - 1) : (int)it->bit_index + (it->report_index - 2) * 8;
            if (btn_idx < 0 || btn_idx >= DEFAULT_BTN_COUNT) continue;
            gamepad_button_id_t bid = default_btn_order[btn_idx];
            gamepad_state_set_button(state, bid, pressed);
        }
    }
    state->updated = true;
}

void hid_map_set_controller_type(hid_map_t *map, hid_controller_type_t ctrl_type)
{
    if (!map) return;
    map->ctrl_type = ctrl_type;
    gamepad_remap_table_t remap;
    bool keep = map->remap_active;
    if (keep) remap = map->remap;
    switch (ctrl_type) {
        case HID_CTRL_PS5:
        case HID_CTRL_PS4:
            set_ps_mapping(map);
            break;
        default:
            set_default_generic_mapping(map);
            break;
    }
    if (keep) hid_map_set_remap(map, &remap);
}
