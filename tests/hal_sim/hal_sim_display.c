/**
 * hal_sim_display.c — Test stub for display HAL
 */
#include "hal_display.h"
#include <string.h>

#define SIM_DISPLAY_LINES 4
#define SIM_DISPLAY_COLS  21

static char sim_lines[SIM_DISPLAY_LINES][SIM_DISPLAY_COLS];

void hal_display_init(void) {
    memset(sim_lines, 0, sizeof(sim_lines));
}

void hal_display_clear(void) {
    memset(sim_lines, 0, sizeof(sim_lines));
}

void hal_display_write_line(uint8_t line, const char *text) {
    if (line >= SIM_DISPLAY_LINES) return;
    strncpy(sim_lines[line], text, SIM_DISPLAY_COLS - 1);
    sim_lines[line][SIM_DISPLAY_COLS - 1] = '\0';
}

bool hal_display_present(void) {
    return true;
}

const char *hal_sim_display_get_line(uint8_t line) {
    if (line >= SIM_DISPLAY_LINES) return "";
    return sim_lines[line];
}
