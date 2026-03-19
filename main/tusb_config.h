/**
 * @file tusb_config.h
 * @brief TinyUSB configuration for X-Input (Vendor class, no HID).
 */
#ifndef TUSB_CONFIG_H
#define TUSB_CONFIG_H

#define CFG_TUD_ENABLED        1
#define CFG_TUD_MAX_SPEED      OPT_MODE_FULL_SPEED

#define CFG_TUD_CDC            0
#define CFG_TUD_MSC            0
#define CFG_TUD_HID            0
#define CFG_TUD_MIDI           0
#define CFG_TUD_VENDOR         4

/* Endpoint 0 for control; Vendor uses EP1 IN, EP2 OUT, 32 bytes. */
#define CFG_TUD_VENDOR_EPSIZE  32

#endif
