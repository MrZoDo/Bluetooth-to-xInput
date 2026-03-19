/**
 * @file usb_descriptors.c
 * @brief Xbox 360 wired controller descriptors — exact match for host compatibility.
 */
#include "usb_descriptors.h"

/* Device Descriptor: bcdUSB 2.0, Vendor 0x045E, Product 0x028E, class 0xFF. */
const uint8_t xinput_device_descriptor[] = {
    0x12,       /* bLength */
    0x01,       /* bDescriptorType (Device) */
    0x00, 0x02, /* bcdUSB 2.0 */
    0xFF,       /* bDeviceClass (Vendor) */
    0xFF,       /* bDeviceSubClass */
    0xFF,       /* bDeviceProtocol */
    0x40,       /* bMaxPacketSize0 64 */
    0x5E, 0x04, /* idVendor 0x045E Microsoft */
    0x8E, 0x02, /* idProduct 0x028E Xbox 360 Controller */
    0x72, 0x05, /* bcdDevice 0x0572 */
    0x01,       /* iManufacturer */
    0x02,       /* iProduct */
    0x03,       /* iSerialNumber */
    0x01        /* bNumConfigurations */
};

#define TUD_VENDOR_DESC_LEN 40
#define CONFIG_TOTAL_LEN (9 + TUD_VENDOR_DESC_LEN * 4)

#define XINPUT_INTERFACE_DESC(itf_num, in_ep, out_ep) \
    /* Interface 0: Vendor 0xFF, SubClass 0x5D, Protocol 0x01 */ \
    0x09, 0x04, (itf_num), 0x00, 0x02, 0xFF, 0x5D, 0x01, 0x00, \
    /* Xbox-specific descriptor (required for 360 recognition) */ \
    0x10, 0x21, 0x10, 0x01, 0x01, 0x24, 0x81, 0x14, 0x03, 0x00, 0x03, 0x13, 0x02, 0x00, 0x03, 0x00, \
    /* Endpoint IN (Interrupt, 32 bytes) */ \
    0x07, 0x05, (in_ep), 0x03, 0x20, 0x00, 0x04, \
    /* Endpoint OUT (Interrupt, 32 bytes) */ \
    0x07, 0x05, (out_ep), 0x03, 0x20, 0x00, 0x08

/* Configuration: 4 interfaces, 8 interrupt endpoints, 32-byte packets. */
const uint8_t xinput_config_descriptor[] = {
    /* Configuration Descriptor */
    0x09,       /* bLength */
    0x02,       /* bDescriptorType (Configuration) */
    (uint8_t)(CONFIG_TOTAL_LEN & 0xFF), (uint8_t)(CONFIG_TOTAL_LEN >> 8), /* wTotalLength */
    0x04,       /* bNumInterfaces */
    0x01,       /* bConfigurationValue */
    0x00,       /* iConfiguration */
    0x80,       /* bmAttributes (Bus Powered) */
    0xFA,       /* bMaxPower 500mA (0xFA * 2mA) */

    XINPUT_INTERFACE_DESC(0, 0x81, 0x01),
    XINPUT_INTERFACE_DESC(1, 0x82, 0x02),
    XINPUT_INTERFACE_DESC(2, 0x83, 0x03),
    XINPUT_INTERFACE_DESC(3, 0x84, 0x04)
};

const char *xinput_string_desc[] = {
    (const char[]){0x09, 0x04},  /* LangID 0x0409 */
    "Microsoft",
    "Xbox 360 Controller",
    "1.0"
};
