/**
 * @file nvs_config.c
 */
#include "nvs_config.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "nvs_cfg";
static nvs_handle_t s_handle = 0;

bool nvs_config_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        err = nvs_flash_erase();
        if (err == ESP_OK) err = nvs_flash_init();
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "nvs_flash_init %d", err);
        return false;
    }
    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "nvs_open %d", err);
        return false;
    }
    return true;
}

void nvs_config_set_configured(void)
{
    if (s_handle == 0) return;
    uint8_t v = 1;
    nvs_set_u8(s_handle, NVS_KEY_FIRST_BOOT, v);
    nvs_commit(s_handle);
}

bool nvs_config_is_first_boot(void)
{
    if (s_handle == 0) return true;
    uint8_t v = 0;
    if (nvs_get_u8(s_handle, NVS_KEY_FIRST_BOOT, &v) != ESP_OK)
        return true;
    return (v == 0);
}

bool nvs_config_save_paired(const uint8_t (*bd_addrs)[NVS_BD_ADDR_LEN], int count)
{
    if (s_handle == 0 || !bd_addrs || count < 0 || count > NVS_MAX_PAIRED_DEVICES) return false;
    size_t len = (size_t)count * NVS_BD_ADDR_LEN;
    esp_err_t err = nvs_set_blob(s_handle, NVS_KEY_PAIRED, bd_addrs, len);
    if (err == ESP_OK) nvs_commit(s_handle);
    return (err == ESP_OK);
}

int nvs_config_load_paired(uint8_t (*bd_addrs)[NVS_BD_ADDR_LEN], int max_count)
{
    if (s_handle == 0 || !bd_addrs || max_count <= 0) return 0;
    size_t len = (size_t)max_count * NVS_BD_ADDR_LEN;
    esp_err_t err = nvs_get_blob(s_handle, NVS_KEY_PAIRED, bd_addrs, &len);
    if (err != ESP_OK) return 0;
    return (int)(len / NVS_BD_ADDR_LEN);
}

bool nvs_config_save_remap(const gamepad_remap_table_t *remap, int ctrl_type)
{
    if (s_handle == 0 || !remap) return false;
    if (nvs_set_blob(s_handle, NVS_KEY_REMAP, remap, sizeof(*remap)) != ESP_OK) return false;
    if (nvs_set_i32(s_handle, NVS_KEY_CTRL_TYPE, (int32_t)ctrl_type) != ESP_OK) return false;
    nvs_commit(s_handle);
    return true;
}

bool nvs_config_load_remap(gamepad_remap_table_t *remap, int *ctrl_type)
{
    if (s_handle == 0 || !remap) return false;
    size_t len = sizeof(*remap);
    if (nvs_get_blob(s_handle, NVS_KEY_REMAP, remap, &len) != ESP_OK) return false;
    int32_t t = 0;
    if (nvs_get_i32(s_handle, NVS_KEY_CTRL_TYPE, &t) != ESP_OK) t = 0;
    if (ctrl_type) *ctrl_type = (int)t;
    return true;
}

void nvs_config_deinit(void)
{
    if (s_handle) {
        nvs_close(s_handle);
        s_handle = 0;
    }
}
