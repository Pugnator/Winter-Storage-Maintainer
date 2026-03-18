/**
 * hal_i2c.h — I2C hardware abstraction for EEPROM bus
 */
#ifndef HAL_I2C_H
#define HAL_I2C_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    HAL_OK      = 0,
    HAL_ERROR   = 1,
    HAL_BUSY    = 2,
    HAL_TIMEOUT = 3
} hal_status_t;

void         hal_i2c_init(void);
hal_status_t hal_i2c_write(uint8_t dev_addr, uint16_t mem_addr,
                           const uint8_t *data, uint16_t len);
hal_status_t hal_i2c_read(uint8_t dev_addr, uint16_t mem_addr,
                          uint8_t *data, uint16_t len);
bool         hal_i2c_busy(void);

#endif /* HAL_I2C_H */
