/**
 * display.c — Display hardware driver
 *
 * Thin wrapper around hal_display_*. On target, sends commands to
 * LCD/OLED via I2C. In test builds, these are HAL sim stubs.
 */
#include "hal/hal_display.h"
#include "config/board_config.h"

/* Display hardware driver is implemented directly via HAL.
 * Functions: hal_display_init, hal_display_clear, hal_display_write_line,
 * hal_display_present are the hardware interface.
 *
 * The actual rendering logic lives in ui_display.c which formats
 * status data and calls these HAL functions.
 */
