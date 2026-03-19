/**
 * @file usb_xinput.c
 * @brief X-Input USB device: 20-byte report and TinyUSB descriptor callbacks.
 */
#include "usb_xinput.h"
#include "usb_descriptors.h"
#include "tusb.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "usb_xinput";

/* X-Input button bitmask (little-endian in report bytes 2-3). */
#define XINPUT_BTN_LB      0x0001
#define XINPUT_BTN_RB      0x0002
#define XINPUT_BTN_GUIDE   0x0004
#define XINPUT_BTN_A       0x0010
#define XINPUT_BTN_B       0x0020
#define XINPUT_BTN_X       0x0040
#define XINPUT_BTN_Y       0x0080
#define XINPUT_BTN_DPAD_U  0x0100
#define XINPUT_BTN_DPAD_D  0x0200
#define XINPUT_BTN_DPAD_L  0x0400
#define XINPUT_BTN_DPAD_R  0x0800
#define XINPUT_BTN_START   0x1000
#define XINPUT_BTN_BACK    0x2000
#define XINPUT_BTN_LS      0x4000
#define XINPUT_BTN_RS      0x8000

static uint16_t state_to_xinput_buttons(const gamepad_state_t *state)
{
    uint16_t b = 0;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_LB))      b |= XINPUT_BTN_LB;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_RB))      b |= XINPUT_BTN_RB;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_GUIDE))   b |= XINPUT_BTN_GUIDE;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_A))       b |= XINPUT_BTN_A;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_B))       b |= XINPUT_BTN_B;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_X))       b |= XINPUT_BTN_X;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_Y))       b |= XINPUT_BTN_Y;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_DPAD_UP))   b |= XINPUT_BTN_DPAD_U;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_DPAD_DOWN)) b |= XINPUT_BTN_DPAD_D;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_DPAD_LEFT)) b |= XINPUT_BTN_DPAD_L;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_DPAD_RIGHT))b |= XINPUT_BTN_DPAD_R;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_START))   b |= XINPUT_BTN_START;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_BACK))    b |= XINPUT_BTN_BACK;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_LS))      b |= XINPUT_BTN_LS;
    if (gamepad_state_get_button(state, GAMEPAD_BTN_RS))      b |= XINPUT_BTN_RS;
    return b;
}

/* Convert normalized axis (-32768..32767) to X-Input byte (0..255); sticks use 128 as center. */
static uint8_t axis_to_byte_center_128(gamepad_axis_t v)
{
    int32_t x = (int32_t)v + 32768;
    if (x < 0) x = 0;
    if (x > 65535) x = 65535;
    return (uint8_t)(x >> 8);
}

static uint8_t axis_to_trigger_byte(gamepad_axis_t v)
{
    if (v < 0) v = 0;
    if (v > 32767) v = 32767;
    return (uint8_t)(v >> 7);
}

/* Build 20-byte X-Input report: 00 14 tt tt xx yy aa aa bb bb 00 00 00 00 00 00 00 00 00 00 */
static void build_report(const gamepad_state_t *state, uint8_t *report)
{
    uint16_t btn = state_to_xinput_buttons(state);
    report[0] = 0x00;  /* Report type */
    report[1] = 0x14;  /* Report length 20 */
    report[2] = (uint8_t)(btn & 0xFF);
    report[3] = (uint8_t)(btn >> 8);
    report[4] = axis_to_trigger_byte(state->axes[GAMEPAD_AXIS_LT]);
    report[5] = axis_to_trigger_byte(state->axes[GAMEPAD_AXIS_RT]);
    report[6] = axis_to_byte_center_128(state->axes[GAMEPAD_AXIS_LX]);
    report[7] = axis_to_byte_center_128(state->axes[GAMEPAD_AXIS_LY]);
    report[8] = axis_to_byte_center_128(state->axes[GAMEPAD_AXIS_RX]);
    report[9] = axis_to_byte_center_128(state->axes[GAMEPAD_AXIS_RY]);
    memset(report + 10, 0, 10);
}

/* TinyUSB descriptor callbacks (weak symbols; we override). */
__attribute__((weak))
uint8_t const *tud_descriptor_device_cb(void)
{
    return xinput_device_descriptor;
}

__attribute__((weak))
uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
    (void)index;
    return xinput_config_descriptor;
}

static uint16_t _desc_str[32];
__attribute__((weak))
uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    (void)langid;
    if (index == 0) {
        _desc_str[1] = 0x0409;
        _desc_str[0] = (TUSB_DESC_STRING << 8) | 2 * 2;
        return _desc_str;
    }
    const char **arr = xinput_string_desc;
    if (index >= 4) return NULL;
    const char *str = arr[index];
    size_t len = strlen(str);
    if (len > 31) len = 31;
    for (size_t i = 0; i < len; i++)
        _desc_str[1 + i] = (uint16_t)(uint8_t)str[i];
    _desc_str[0] = (TUSB_DESC_STRING << 8) | (2 * len + 2);
    return _desc_str;
}

bool usb_xinput_init(void)
{
    ESP_LOGI(TAG, "X-Input USB init (VID 045E, PID 028E)");
    /* TinyUSB is started by the tinyusb component (tinyusb_driver_install in main). */
    return true;
}

bool usb_xinput_send_report(uint8_t player_index, const gamepad_state_t *state)
{
    if (player_index >= CFG_TUD_VENDOR) return false;
    if (!state) return false;
    if (!tud_mounted() || !tud_vendor_n_mounted(player_index)) return false;
    uint8_t report[XINPUT_REPORT_SIZE];
    build_report(state, report);
    return tud_vendor_n_write(player_index, report, sizeof(report));
}

bool usb_xinput_connected(uint8_t player_index)
{
    if (player_index >= CFG_TUD_VENDOR) return false;
    return tud_mounted() && tud_vendor_n_mounted(player_index);
}

void usb_xinput_deinit(void)
{
    /* TinyUSB deinit is done at driver level; no extra cleanup. */
}
