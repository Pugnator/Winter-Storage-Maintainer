/**
 * gsm_report.h — GSM status and fault report formatting
 */
#ifndef GSM_REPORT_H
#define GSM_REPORT_H

#include "charger_types.h"

void gsm_report_init(void);
void gsm_report_status(const charger_status_t *status);
void gsm_report_fault(fault_type_t ft, uint16_t value,
                       charger_state_t state, const measurements_t *m);

#endif /* GSM_REPORT_H */
