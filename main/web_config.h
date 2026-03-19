/**
 * @file web_config.h
 * @brief SoftAP + Captive Portal + mDNS (config.local) + Web Server for BT scan/pair/remap.
 *
 * Buffers allocated from PSRAM where possible to keep internal RAM for USB/BT.
 */
#ifndef WEB_CONFIG_H
#define WEB_CONFIG_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WEB_AP_SSID       "ESP32-Gamepad-Config"
#define WEB_AP_PASSWORD   "gamepad123"
#define WEB_AP_CHANNEL    6
#define WEB_MDNS_HOST     "config"

/**
 * @brief Start Config Mode: SoftAP + captive portal + mDNS + HTTP server.
 * Call when first boot or BOOT long press.
 */
bool web_config_start(void);

/**
 * @brief Stop Config Mode; free PSRAM buffers and stop WiFi.
 */
void web_config_stop(void);

/**
 * @brief Return true if config mode is active.
 */
bool web_config_is_active(void);

#ifdef __cplusplus
}
#endif

#endif /* WEB_CONFIG_H */
