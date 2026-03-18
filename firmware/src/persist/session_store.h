/**
 * session_store.h — Session ring buffer persistence (16 entries)
 */
#ifndef SESSION_STORE_H
#define SESSION_STORE_H

#include "charger_types.h"
#include <stdbool.h>

void session_store_init(void);
bool session_store_log(const charge_session_t *session);
uint8_t session_store_get_count(void);

#endif /* SESSION_STORE_H */
