/**
 * @file watchdog.h
 * @brief Task watchdog and USB disconnect recovery.
 */
#ifndef WATCHDOG_H
#define WATCHDOG_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Subscribe current task to task WDT (call from usb_task, bt_task, web_task).
 */
void watchdog_subscribe_current_task(void);

/**
 * @brief Feed the task WDT (call periodically in each task).
 */
void watchdog_feed(void);

/**
 * @brief Notify that USB was disconnected; trigger recovery (e.g. re-init TinyUSB).
 */
void watchdog_notify_usb_disconnect(void);

/**
 * @brief Check if USB disconnect recovery is pending.
 */
bool watchdog_usb_recovery_pending(void);

/**
 * @brief Clear USB recovery flag after recovery is done.
 */
void watchdog_usb_recovery_done(void);

#ifdef __cplusplus
}
#endif

#endif /* WATCHDOG_H */
