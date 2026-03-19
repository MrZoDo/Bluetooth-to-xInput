/**
 * @file usb_descriptors.h
 * @brief Microsoft Xbox 360 wired controller USB descriptors (VID 0x045E, PID 0x028E).
 *
 * Vendor-specific device; not standard HID. Interface 0: class 0xFF, subclass 0x5D, protocol 0x01.
 * Matches LG TV / GeForce Now expectations for an Xbox 360 controller.
 */
#ifndef USB_DESCRIPTORS_H
#define USB_DESCRIPTORS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Device descriptor: Microsoft Xbox 360 controller. */
extern const uint8_t xinput_device_descriptor[];

/** Configuration descriptor (interface + endpoints). */
extern const uint8_t xinput_config_descriptor[];

/** String descriptor table (manufacturer, product, serial). */
extern const char *xinput_string_desc[];

#ifdef __cplusplus
}
#endif

#endif /* USB_DESCRIPTORS_H */
