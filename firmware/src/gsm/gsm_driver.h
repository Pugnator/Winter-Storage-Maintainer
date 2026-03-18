/**
 * gsm_driver.h — Non-blocking GSM module AT command driver
 */
#ifndef GSM_DRIVER_H
#define GSM_DRIVER_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    GSM_ABSENT,
    GSM_PROBING,
    GSM_ONLINE,
    GSM_OFFLINE
} gsm_module_state_t;

void               gsm_driver_init(void);
void               gsm_driver_step(uint32_t tick);
gsm_module_state_t gsm_driver_get_state(void);
bool               gsm_driver_send(const char *msg);
bool               gsm_driver_line_available(void);
bool               gsm_driver_read_line(char *buf, uint16_t buf_size);

#endif /* GSM_DRIVER_H */
