/**
 * @file board_io.h
 * @brief BOOT button — long press for Config Mode.
 */
#ifndef BOARD_IO_H
#define BOARD_IO_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Long press duration (ms) to enter config mode. */
#define BOARD_BOOT_LONG_PRESS_MS  2000

/**
 * @brief Initialize BOOT button GPIO.
 */
void board_io_init(void);

/**
 * @brief Poll for long press; call periodically (e.g. from main loop or low-pri task).
 * @return true if long press detected (enter config mode).
 */
bool board_io_check_config_trigger(void);

#ifdef __cplusplus
}
#endif

#endif /* BOARD_IO_H */
