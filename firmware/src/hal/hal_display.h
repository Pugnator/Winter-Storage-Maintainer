/**
 * hal_display.h — Display driver abstraction for local UI
 */
#ifndef HAL_DISPLAY_H
#define HAL_DISPLAY_H

#include <stdint.h>
#include <stdbool.h>

void hal_display_init(void);
void hal_display_clear(void);
void hal_display_write_line(uint8_t line, const char *text);
bool hal_display_present(void);

#endif /* HAL_DISPLAY_H */
