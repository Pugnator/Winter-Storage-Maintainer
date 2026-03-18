/**
 * board_config.h — Pin assignments, peripheral mapping, clock configuration
 *
 * All hardware-dependent constants are defined here. No magic numbers
 * in driver or application code. Per Constitution Principle III.
 */
#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include <stdint.h>

/* ── System Clock ───────────────────────────────────────────────── */
#define SYSCLK_HZ           72000000U   /* 72 MHz from HSE + PLL  */
#define HSE_HZ               8000000U   /* 8 MHz external crystal  */
#define APB1_HZ             36000000U   /* APB1 max 36 MHz         */
#define APB2_HZ             72000000U   /* APB2 max 72 MHz         */

/* ── ADC Channel → Physical Pin Mapping ─────────────────────────── */
/* ADC1 channels on STM32F103, all on GPIOA */
#define ADC_VEXT_CHANNEL        0       /* PA0 — ADC1_IN0  */
#define ADC_IOUT_CHANNEL        1       /* PA1 — ADC1_IN1  */
#define ADC_VINT_CHANNEL        2       /* PA2 — ADC1_IN2  */
#define ADC_TEMP_BOARD_CHANNEL  3       /* PA3 — ADC1_IN3  */
#define ADC_TEMP_EXT_CHANNEL    4       /* PA4 — ADC1_IN4  */
#define ADC_NUM_CHANNELS        5

/* ADC resolution: 12-bit → 0–4095 */
#define ADC_MAX_RAW          4095U
#define ADC_VREF_MV          3300U      /* Reference voltage in mV */

/* ── ADC Voltage Divider Scaling ────────────────────────────────── */
/* R1/R2 divider: full scale 17V → 3.3V. Raw * scale / 4096 = mV  */
#define VEXT_SCALE_NUM       5273U      /* 17000 * 4096 / 3300 / 4096 ≈ 5.152; use num/denom */
#define VEXT_SCALE_DENOM     1024U
#define VINT_SCALE_NUM       5273U      /* Same divider ratio assumed */
#define VINT_SCALE_DENOM     1024U

/* Current sense: 0–3A → 0–3.3V via shunt amplifier */
#define IOUT_SCALE_NUM       3000U      /* 3000 mA full-scale */
#define IOUT_SCALE_DENOM     4096U

/* ── GPIO Pin Assignments ───────────────────────────────────────── */
/* Output pins */
#define GPIO_PORT_OUTPUT_EN  'B'        /* PB0 — DC-DC output enable */
#define GPIO_PIN_OUTPUT_EN   0
#define GPIO_PORT_LED_FAULT  'B'        /* PB1 — Fault LED */
#define GPIO_PIN_LED_FAULT   1
#define GPIO_PORT_LED_CHARGE 'B'        /* PB2 — Charging LED */
#define GPIO_PIN_LED_CHARGE  2

/* Input pins */
#define GPIO_PORT_POL_SENSE  'B'        /* PB3 — Polarity sense */
#define GPIO_PIN_POL_SENSE   3
#define GPIO_PORT_BTN_START  'B'        /* PB4 — Start/Stop button */
#define GPIO_PIN_BTN_START   4
#define GPIO_PORT_BTN_MODE   'B'        /* PB5 — Mode select button */
#define GPIO_PIN_BTN_MODE    5

/* ── I2C (EEPROM) ──────────────────────────────────────────────── */
#define EEPROM_I2C_DEV_ADDR  0x50       /* Standard AT24Cxx address */
#define EEPROM_PAGE_SIZE     16         /* AT24C08 page size */
#define EEPROM_WRITE_TIME_MS 5          /* Max page write time */
#define EEPROM_SIZE_BYTES    1024       /* 1 KB EEPROM (AT24C08) */

/* I2C1: PB6 = SCL, PB7 = SDA */
#define I2C_PORT             'B'
#define I2C_SCL_PIN          6
#define I2C_SDA_PIN          7

/* ── UART (GSM Module) ─────────────────────────────────────────── */
#define GSM_UART_BAUD        9600U
/* USART1: PA9 = TX, PA10 = RX */
#define UART_PORT            'A'
#define UART_TX_PIN          9
#define UART_RX_PIN          10

/* UART buffer sizes */
#define UART_TX_BUF_SIZE     256
#define UART_RX_BUF_SIZE     256

/* ── Display ────────────────────────────────────────────────────── */
/* If using I2C display, shares I2C1 bus with EEPROM */
#define DISPLAY_I2C_ADDR     0x3C       /* Common SSD1306 address */
#define DISPLAY_LINES        4
#define DISPLAY_COLS         20

/* ── Watchdog ───────────────────────────────────────────────────── */
#define WATCHDOG_TIMEOUT_MS  500        /* 500 ms watchdog period */

/* ── SysTick ────────────────────────────────────────────────────── */
#define SYSTICK_HZ           1000       /* 1 ms tick resolution */

#endif /* BOARD_CONFIG_H */
