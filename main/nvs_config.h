/**
 * @file nvs_config.h
 * @brief NVS: paired controllers, button remap, config mode flag.
 */
#ifndef NVS_CONFIG_H
#define NVS_CONFIG_H

#include "gamepad_state.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NVS_NAMESPACE     "gamepad"
#define NVS_KEY_PAIRED    "paired"   /* Blob: list of 6-byte BD addrs */
#define NVS_KEY_REMAP     "remap"    /* gamepad_remap_table_t */
#define NVS_KEY_CTRL_TYPE "ctype"    /* hid_controller_type_t */
#define NVS_KEY_FIRST_BOOT "first"   /* uint8_t: 0 = already configured */

#define NVS_MAX_PAIRED_DEVICES 4
#define NVS_BD_ADDR_LEN 6

/**
 * @brief Initialize NVS and load defaults if first boot.
 */
bool nvs_config_init(void);

/**
 * @brief Mark that we have been configured (clear first-boot flag).
 */
void nvs_config_set_configured(void);

/**
 * @brief Return true if this is first boot (never configured).
 */
bool nvs_config_is_first_boot(void);

/**
 * @brief Save paired device addresses (up to NVS_MAX_PAIRED_DEVICES).
 */
bool nvs_config_save_paired(const uint8_t (*bd_addrs)[NVS_BD_ADDR_LEN], int count);

/**
 * @brief Load paired device addresses; return count.
 */
int nvs_config_load_paired(uint8_t (*bd_addrs)[NVS_BD_ADDR_LEN], int max_count);

/**
 * @brief Save remap table and controller type.
 */
bool nvs_config_save_remap(const gamepad_remap_table_t *remap, int ctrl_type);

/**
 * @brief Load remap table and controller type; return true if valid data.
 */
bool nvs_config_load_remap(gamepad_remap_table_t *remap, int *ctrl_type);

void nvs_config_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* NVS_CONFIG_H */
