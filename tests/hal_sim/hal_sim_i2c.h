/**
 * hal_sim_i2c.h — Test injection/spy for I2C simulation
 */
#ifndef HAL_SIM_I2C_H
#define HAL_SIM_I2C_H

#include <stdint.h>
#include <stdbool.h>

void     hal_sim_i2c_set_fail(bool fail);
void     hal_sim_i2c_set_busy(bool busy);
uint8_t *hal_sim_i2c_get_eeprom(void);
void     hal_sim_i2c_corrupt_byte(uint16_t addr);

#endif /* HAL_SIM_I2C_H */
