/**
 * @file board_io.c
 * @brief BOOT button on ESP32-S3 (GPIO 0).
 */
#include "board_io.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/timers.h"
#include <string.h>

#define BOOT_GPIO    GPIO_NUM_0
#define DEBOUNCE_MS  50

static const char *TAG = "board_io";
static int64_t s_press_start_us = 0;
static bool s_was_pressed = false;

void board_io_init(void)
{
    gpio_config_t io = {
        .pin_bit_mask = (1ULL << BOOT_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io);
}

bool board_io_check_config_trigger(void)
{
    bool pressed = (gpio_get_level(BOOT_GPIO) == 0);  /* Active low */
    int64_t now_us = esp_timer_get_time();
    if (pressed) {
        if (!s_was_pressed) {
            s_was_pressed = true;
            s_press_start_us = now_us;
        } else {
            int64_t elapsed_ms = (now_us - s_press_start_us) / 1000;
            if (elapsed_ms >= BOARD_BOOT_LONG_PRESS_MS) {
                s_was_pressed = false;
                ESP_LOGI(TAG, "Config trigger: long press");
                return true;
            }
        }
    } else {
        s_was_pressed = false;
    }
    return false;
}
