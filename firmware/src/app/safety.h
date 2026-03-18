/**
 * safety.h — Protection subsystem interface
 *
 * Per contracts/module-interfaces.md:
 *   safety_check() MUST be called every main-loop iteration before
 *   any output-enable decision. Its return value has absolute precedence.
 */
#ifndef SAFETY_H
#define SAFETY_H

#include "charger_types.h"

void     safety_init(void);
uint16_t safety_check(const measurements_t *m);
uint16_t safety_get_fault_mask(void);
bool     safety_clear_fault(fault_type_t type, const measurements_t *m);
bool     safety_output_permitted(void);

#endif /* SAFETY_H */
