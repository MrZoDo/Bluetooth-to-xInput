/**
 * @file watchdog.c
 */
#include "watchdog.h"
#include "esp_task_wdt.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <stdatomic.h>

static const char *TAG = "watchdog";
static atomic_bool s_usb_recovery_pending = false;
static SemaphoreHandle_t s_usb_recovery_mux __attribute__((unused)) = NULL;

void watchdog_subscribe_current_task(void)
{
    esp_task_wdt_add(NULL);
}

void watchdog_feed(void)
{
    esp_task_wdt_reset();
}

void watchdog_notify_usb_disconnect(void)
{
    atomic_store(&s_usb_recovery_pending, true);
    ESP_LOGW(TAG, "USB disconnect — recovery pending");
}

bool watchdog_usb_recovery_pending(void)
{
    return atomic_load(&s_usb_recovery_pending);
}

void watchdog_usb_recovery_done(void)
{
    atomic_store(&s_usb_recovery_pending, false);
}
