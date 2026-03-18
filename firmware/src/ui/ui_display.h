/**
 * ui_display.h — UI display rendering
 */
#ifndef UI_DISPLAY_H
#define UI_DISPLAY_H

#include "charger_types.h"
#include <stddef.h>

void         ui_display_init(void);
void         ui_display_update(const charger_status_t *status);
const char  *ui_state_name(charger_state_t state);
const char  *ui_fault_name(fault_type_t fault);
void         ui_format_voltage(char *buf, size_t len, uint16_t mv);
void         ui_format_current(char *buf, size_t len, uint16_t ma);

#endif /* UI_DISPLAY_H */
