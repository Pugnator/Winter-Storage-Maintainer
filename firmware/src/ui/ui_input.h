/**
 * ui_input.h — UI button input with debounce
 */
#ifndef UI_INPUT_H
#define UI_INPUT_H

#include "charger_types.h"

void        ui_input_init(void);
void        ui_input_update(uint32_t tick);
ui_event_t  ui_input_get_event(void);

#endif /* UI_INPUT_H */
