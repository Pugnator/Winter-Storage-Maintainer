/**
 * gsm_commands.h — GSM SMS command parsing and response formatting
 */
#ifndef GSM_COMMANDS_H
#define GSM_COMMANDS_H

#include "charger_types.h"

void          gsm_commands_init(void);
void          gsm_commands_step(void);
gsm_command_t gsm_commands_parse(const char *line);
gsm_command_t gsm_commands_get_pending(void);
void          gsm_commands_format_ack(char *buf, uint16_t buf_size,
                                       const char *verb, bool accepted,
                                       const char *reason, charger_state_t state);

#endif /* GSM_COMMANDS_H */
