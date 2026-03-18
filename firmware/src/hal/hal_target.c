/**
 * hal_target.c — STM32F103 register-level HAL implementation
 *
 * Wires all HAL interface functions to STM32F1xx peripherals:
 *   ADC1, GPIOA/B, I2C1, USART1, SysTick, IWDG
 *
 * Only compiled for the ARM target build (excluded by UNIT_TEST guard).
 */
#ifndef UNIT_TEST

#include "hal/hal_adc.h"
#include "hal/hal_gpio.h"
#include "hal/hal_i2c.h"
#include "hal/hal_uart.h"
#include "hal/hal_timer.h"
#include "hal/hal_watchdog.h"
#include "hal/hal_display.h"
#include "config/board_config.h"

#include <stddef.h>

/* =========================================================================
 * STM32F103 register definitions (subset needed for charger peripherals)
 * ========================================================================= */

/* Base addresses */
#define PERIPH_BASE         0x40000000UL
#define APB1_BASE           PERIPH_BASE
#define APB2_BASE           (PERIPH_BASE + 0x10000UL)
#define AHB_BASE            (PERIPH_BASE + 0x20000UL)

/* RCC */
#define RCC_BASE            (AHB_BASE + 0x1000UL)
#define RCC_APB2ENR         (*(volatile uint32_t *)(RCC_BASE + 0x18))
#define RCC_APB1ENR         (*(volatile uint32_t *)(RCC_BASE + 0x1C))

#define RCC_APB2ENR_IOPAEN  (1UL << 2)
#define RCC_APB2ENR_IOPBEN  (1UL << 3)
#define RCC_APB2ENR_ADC1EN  (1UL << 9)
#define RCC_APB2ENR_USART1EN (1UL << 14)
#define RCC_APB1ENR_I2C1EN  (1UL << 21)

/* GPIO */
#define GPIOA_BASE          (APB2_BASE + 0x0800UL)
#define GPIOB_BASE          (APB2_BASE + 0x0C00UL)

typedef struct {
    volatile uint32_t CRL;
    volatile uint32_t CRH;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t BRR;
    volatile uint32_t LCKR;
} gpio_regs_t;

#define GPIOA   ((gpio_regs_t *)GPIOA_BASE)
#define GPIOB   ((gpio_regs_t *)GPIOB_BASE)

/* ADC1 */
#define ADC1_BASE           (APB2_BASE + 0x2400UL)

typedef struct {
    volatile uint32_t SR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SMPR1;
    volatile uint32_t SMPR2;
    volatile uint32_t JOFR1;
    volatile uint32_t JOFR2;
    volatile uint32_t JOFR3;
    volatile uint32_t JOFR4;
    volatile uint32_t HTR;
    volatile uint32_t LTR;
    volatile uint32_t SQR1;
    volatile uint32_t SQR2;
    volatile uint32_t SQR3;
    volatile uint32_t JSQR;
    volatile uint32_t JDR1;
    volatile uint32_t JDR2;
    volatile uint32_t JDR3;
    volatile uint32_t JDR4;
    volatile uint32_t DR;
} adc_regs_t;

#define ADC1    ((adc_regs_t *)ADC1_BASE)

#define ADC_SR_EOC          (1UL << 1)
#define ADC_CR2_ADON        (1UL << 0)
#define ADC_CR2_SWSTART     (1UL << 22)
#define ADC_CR2_EXTTRIG     (1UL << 20)
#define ADC_CR2_EXTSEL_SWSTART (7UL << 17)

/* I2C1 */
#define I2C1_BASE           (APB1_BASE + 0x5400UL)

typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t OAR1;
    volatile uint32_t OAR2;
    volatile uint32_t DR;
    volatile uint32_t SR1;
    volatile uint32_t SR2;
    volatile uint32_t CCR;
    volatile uint32_t TRISE;
} i2c_regs_t;

#define I2C1    ((i2c_regs_t *)I2C1_BASE)

#define I2C_CR1_PE          (1UL << 0)
#define I2C_CR1_START       (1UL << 8)
#define I2C_CR1_STOP        (1UL << 9)
#define I2C_CR1_ACK         (1UL << 10)
#define I2C_SR1_SB          (1UL << 0)
#define I2C_SR1_ADDR        (1UL << 1)
#define I2C_SR1_BTF         (1UL << 2)
#define I2C_SR1_TXE         (1UL << 7)
#define I2C_SR1_RXNE        (1UL << 6)
#define I2C_SR2_BUSY        (1UL << 1)

/* USART1 */
#define USART1_BASE         (APB2_BASE + 0x3800UL)

typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
    volatile uint32_t GTPR;
} usart_regs_t;

#define USART1  ((usart_regs_t *)USART1_BASE)

#define USART_SR_TXE        (1UL << 7)
#define USART_SR_TC          (1UL << 6)
#define USART_SR_RXNE       (1UL << 5)
#define USART_CR1_UE        (1UL << 13)
#define USART_CR1_TE        (1UL << 3)
#define USART_CR1_RE        (1UL << 2)

/* SysTick (ARM core peripheral) */
#define SYSTICK_BASE        0xE000E010UL

typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t LOAD;
    volatile uint32_t VAL;
    volatile uint32_t CALIB;
} systick_regs_t;

#define SYSTICK ((systick_regs_t *)SYSTICK_BASE)

#define SYSTICK_CTRL_ENABLE     (1UL << 0)
#define SYSTICK_CTRL_TICKINT    (1UL << 1)
#define SYSTICK_CTRL_CLKSOURCE  (1UL << 2)
#define SYSTICK_CTRL_COUNTFLAG  (1UL << 16)

/* IWDG (Independent watchdog) */
#define IWDG_BASE           (APB1_BASE + 0x3000UL)

typedef struct {
    volatile uint32_t KR;
    volatile uint32_t PR;
    volatile uint32_t RLR;
    volatile uint32_t SR;
} iwdg_regs_t;

#define IWDG    ((iwdg_regs_t *)IWDG_BASE)

#define IWDG_KR_FEED       0xAAAAU
#define IWDG_KR_UNLOCK     0x5555U
#define IWDG_KR_START      0xCCCCU

/* RCC status register for watchdog reset detection */
#define RCC_CSR             (*(volatile uint32_t *)(RCC_BASE + 0x24))
#define RCC_CSR_IWDGRSTF    (1UL << 29)
#define RCC_CSR_RMVF        (1UL << 24)

/* =========================================================================
 * Static state
 * ========================================================================= */

static volatile uint32_t systick_count = 0;
static bool iwdg_was_reset = false;

/* Current ADC channel for scan */
static uint8_t  adc_scan_idx = 0;
static uint16_t adc_results[ADC_NUM_CHANNELS];
static bool     adc_scan_done = false;

/* UART RX ring buffer */
static volatile uint8_t uart_rx_buf[UART_RX_BUF_SIZE];
static volatile uint16_t uart_rx_head = 0;
static volatile uint16_t uart_rx_tail = 0;

/* =========================================================================
 * Helper: configure GPIO pin mode
 * ========================================================================= */

static gpio_regs_t *gpio_port_ptr(char port) {
    return (port == 'A') ? GPIOA : GPIOB;
}

static void gpio_set_mode(char port, uint8_t pin, uint8_t mode_cnf) {
    gpio_regs_t *gpio = gpio_port_ptr(port);
    volatile uint32_t *cr = (pin < 8) ? &gpio->CRL : &gpio->CRH;
    uint8_t shift = (pin % 8) * 4;
    *cr = (*cr & ~(0xFUL << shift)) | ((uint32_t)mode_cnf << shift);
}

/* =========================================================================
 * HAL GPIO
 * ========================================================================= */

void hal_gpio_init(void) {
    /* Enable GPIOA and GPIOB clocks */
    RCC_APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN;

    /* Output pins: push-pull, 2 MHz (mode=0x2, cnf=0x0 → 0x02) */
    gpio_set_mode(GPIO_PORT_OUTPUT_EN,  GPIO_PIN_OUTPUT_EN,  0x02);
    gpio_set_mode(GPIO_PORT_LED_FAULT,  GPIO_PIN_LED_FAULT,  0x02);
    gpio_set_mode(GPIO_PORT_LED_CHARGE, GPIO_PIN_LED_CHARGE, 0x02);

    /* Input pins: input with pull-up (mode=0x0, cnf=0x2 → 0x08) */
    gpio_set_mode(GPIO_PORT_POL_SENSE, GPIO_PIN_POL_SENSE, 0x08);
    gpio_set_mode(GPIO_PORT_BTN_START, GPIO_PIN_BTN_START, 0x08);
    gpio_set_mode(GPIO_PORT_BTN_MODE,  GPIO_PIN_BTN_MODE,  0x08);

    /* Enable pull-ups on input pins */
    GPIOB->ODR |= (1UL << GPIO_PIN_POL_SENSE)
                |  (1UL << GPIO_PIN_BTN_START)
                |  (1UL << GPIO_PIN_BTN_MODE);

    /* Default outputs low */
    GPIOB->BRR = (1UL << GPIO_PIN_OUTPUT_EN)
               | (1UL << GPIO_PIN_LED_FAULT)
               | (1UL << GPIO_PIN_LED_CHARGE);
}

void hal_gpio_write(gpio_pin_t pin, bool state) {
    gpio_regs_t *gpio = GPIOB;
    uint8_t hw_pin;

    switch (pin) {
        case GPIO_OUTPUT_ENABLE: hw_pin = GPIO_PIN_OUTPUT_EN;  break;
        case GPIO_LED_FAULT:     hw_pin = GPIO_PIN_LED_FAULT;  break;
        case GPIO_LED_CHARGING:  hw_pin = GPIO_PIN_LED_CHARGE; break;
        default: return;
    }

    if (state) {
        gpio->BSRR = (1UL << hw_pin);
    } else {
        gpio->BRR = (1UL << hw_pin);
    }
}

bool hal_gpio_read(gpio_pin_t pin) {
    uint8_t hw_pin;

    switch (pin) {
        case GPIO_POLARITY_SENSE: hw_pin = GPIO_PIN_POL_SENSE; break;
        case GPIO_BTN_START_STOP: hw_pin = GPIO_PIN_BTN_START;  break;
        case GPIO_BTN_MODE:       hw_pin = GPIO_PIN_BTN_MODE;   break;
        default: return false;
    }

    return (GPIOB->IDR & (1UL << hw_pin)) != 0;
}

/* =========================================================================
 * HAL ADC
 * ========================================================================= */

void hal_adc_init(void) {
    /* Enable ADC1 clock */
    RCC_APB2ENR |= RCC_APB2ENR_ADC1EN;

    /* Configure PA0–PA4 as analog input (mode=0x0, cnf=0x0 → 0x00) */
    for (uint8_t i = 0; i <= 4; i++) {
        gpio_set_mode('A', i, 0x00);
    }

    /* ADC configuration: software trigger, single conversion */
    ADC1->CR2 = ADC_CR2_EXTSEL_SWSTART | ADC_CR2_EXTTRIG;

    /* Sample time: 71.5 cycles for all 5 channels (SMPR2 bits) */
    ADC1->SMPR2 = 0x00006DB6UL; /* 0b110 for each of ch 0-4 (71.5 cycles) */

    /* Power on ADC */
    ADC1->CR2 |= ADC_CR2_ADON;

    /* Stabilisation delay (~1 µs at 72 MHz) */
    for (volatile uint32_t i = 0; i < 72; i++) { /* ~1 µs */ }

    /* Calibration */
    ADC1->CR2 |= ADC_CR2_ADON; /* Second ADON triggers calibration with CAL bit */

    adc_scan_idx = 0;
    adc_scan_done = false;
}

uint16_t hal_adc_read_raw(adc_channel_t ch) {
    if (ch >= ADC_CH_COUNT) return 0;
    return adc_results[ch];
}

void hal_adc_start_conversion(void) {
    adc_scan_idx = 0;
    adc_scan_done = false;

    /* Scan all channels sequentially via software */
    for (uint8_t ch = 0; ch < ADC_NUM_CHANNELS; ch++) {
        /* Select channel in SQR3 (single conversion) */
        ADC1->SQR3 = ch;
        ADC1->SQR1 = 0; /* 1 conversion in sequence */

        /* Start conversion */
        ADC1->CR2 |= ADC_CR2_SWSTART;

        /* Wait for end-of-conversion */
        while (!(ADC1->SR & ADC_SR_EOC)) { /* spin */ }

        adc_results[ch] = (uint16_t)(ADC1->DR & 0x0FFF);
    }

    adc_scan_done = true;
}

bool hal_adc_conversion_ready(void) {
    return adc_scan_done;
}

/* =========================================================================
 * HAL Timer (SysTick)
 * ========================================================================= */

void hal_timer_init(void) {
    /* Configure SysTick for 1 kHz interrupt */
    SYSTICK->LOAD = (SYSCLK_HZ / SYSTICK_HZ) - 1;
    SYSTICK->VAL  = 0;
    SYSTICK->CTRL = SYSTICK_CTRL_ENABLE | SYSTICK_CTRL_TICKINT | SYSTICK_CTRL_CLKSOURCE;
    systick_count = 0;
}

uint32_t hal_timer_get_tick(void) {
    return systick_count;
}

void hal_timer_delay_ms(uint32_t ms) {
    uint32_t start = systick_count;
    while ((systick_count - start) < ms) {
        /* busy-wait */
    }
}

/* SysTick interrupt handler */
void SysTick_Handler(void) {
    systick_count++;
}

/* =========================================================================
 * HAL Watchdog (IWDG)
 * ========================================================================= */

void hal_watchdog_init(uint32_t timeout_ms) {
    /* Check if previous reset was caused by IWDG */
    iwdg_was_reset = (RCC_CSR & RCC_CSR_IWDGRSTF) != 0;
    /* Clear reset flags */
    RCC_CSR |= RCC_CSR_RMVF;

    /* Configure IWDG:
     * LSI ≈ 40 kHz. Prescaler /64 → 625 Hz tick → 1.6 ms per tick
     * reload = timeout_ms / 1.6 ≈ timeout_ms * 625 / 1000 */
    uint32_t reload = (timeout_ms * 625) / 1000;
    if (reload > 0xFFF) reload = 0xFFF;

    IWDG->KR  = IWDG_KR_UNLOCK;
    IWDG->PR  = 4;  /* prescaler /64 */
    IWDG->RLR = reload;

    /* Wait for registers to update */
    while (IWDG->SR != 0) { /* spin */ }

    /* Start watchdog */
    IWDG->KR = IWDG_KR_START;
    IWDG->KR = IWDG_KR_FEED;
}

void hal_watchdog_kick(void) {
    IWDG->KR = IWDG_KR_FEED;
}

bool hal_watchdog_was_reset(void) {
    return iwdg_was_reset;
}

/* =========================================================================
 * HAL I2C (for EEPROM)
 * ========================================================================= */

void hal_i2c_init(void) {
    /* Enable I2C1 clock */
    RCC_APB1ENR |= RCC_APB1ENR_I2C1EN;

    /* PB6 (SCL) and PB7 (SDA): alternate function open-drain, 2 MHz */
    /* mode=0x2, cnf=0x3 → 0x0E */
    gpio_set_mode(I2C_PORT, I2C_SCL_PIN, 0x0E);
    gpio_set_mode(I2C_PORT, I2C_SDA_PIN, 0x0E);

    /* I2C clock config: APB1 = 36 MHz, standard mode 100 kHz */
    I2C1->CR2 = 36; /* Peripheral clock = 36 MHz */
    I2C1->CCR = 180; /* 36 MHz / (2 × 100 kHz) = 180 */
    I2C1->TRISE = 37; /* (36 MHz × 1000 ns / 1e9) + 1 = 37 */

    I2C1->CR1 = I2C_CR1_PE; /* Enable I2C */
}

hal_status_t hal_i2c_write(uint8_t dev_addr, uint16_t mem_addr,
                           const uint8_t *data, uint16_t len) {
    /* Wait until bus free */
    uint32_t timeout = 10000;
    while ((I2C1->SR2 & I2C_SR2_BUSY) && --timeout) { /* spin */ }
    if (!timeout) return HAL_TIMEOUT;

    /* Generate START */
    I2C1->CR1 |= I2C_CR1_START;
    timeout = 10000;
    while (!(I2C1->SR1 & I2C_SR1_SB) && --timeout) { /* spin */ }
    if (!timeout) return HAL_TIMEOUT;

    /* Send device address (write) */
    I2C1->DR = (uint8_t)(dev_addr << 1);
    timeout = 10000;
    while (!(I2C1->SR1 & I2C_SR1_ADDR) && --timeout) { /* spin */ }
    if (!timeout) { I2C1->CR1 |= I2C_CR1_STOP; return HAL_TIMEOUT; }
    (void)I2C1->SR2; /* Clear ADDR flag */

    /* Send memory address byte */
    I2C1->DR = (uint8_t)(mem_addr & 0xFF);
    timeout = 10000;
    while (!(I2C1->SR1 & I2C_SR1_TXE) && --timeout) { /* spin */ }
    if (!timeout) { I2C1->CR1 |= I2C_CR1_STOP; return HAL_TIMEOUT; }

    /* Send data bytes */
    for (uint16_t i = 0; i < len; i++) {
        I2C1->DR = data[i];
        timeout = 10000;
        while (!(I2C1->SR1 & I2C_SR1_TXE) && --timeout) { /* spin */ }
        if (!timeout) { I2C1->CR1 |= I2C_CR1_STOP; return HAL_TIMEOUT; }
    }

    /* Wait for BTF then STOP */
    timeout = 10000;
    while (!(I2C1->SR1 & I2C_SR1_BTF) && --timeout) { /* spin */ }
    I2C1->CR1 |= I2C_CR1_STOP;

    return HAL_OK;
}

hal_status_t hal_i2c_read(uint8_t dev_addr, uint16_t mem_addr,
                          uint8_t *data, uint16_t len) {
    if (len == 0) return HAL_ERROR;

    /* Wait until bus free */
    uint32_t timeout = 10000;
    while ((I2C1->SR2 & I2C_SR2_BUSY) && --timeout) { /* spin */ }
    if (!timeout) return HAL_TIMEOUT;

    /* Dummy write to set memory address */
    I2C1->CR1 |= I2C_CR1_START;
    timeout = 10000;
    while (!(I2C1->SR1 & I2C_SR1_SB) && --timeout) { /* spin */ }
    if (!timeout) return HAL_TIMEOUT;

    I2C1->DR = (uint8_t)(dev_addr << 1); /* Write mode */
    timeout = 10000;
    while (!(I2C1->SR1 & I2C_SR1_ADDR) && --timeout) { /* spin */ }
    if (!timeout) { I2C1->CR1 |= I2C_CR1_STOP; return HAL_TIMEOUT; }
    (void)I2C1->SR2;

    I2C1->DR = (uint8_t)(mem_addr & 0xFF);
    timeout = 10000;
    while (!(I2C1->SR1 & I2C_SR1_TXE) && --timeout) { /* spin */ }
    if (!timeout) { I2C1->CR1 |= I2C_CR1_STOP; return HAL_TIMEOUT; }

    /* Repeated START for read */
    I2C1->CR1 |= I2C_CR1_START;
    timeout = 10000;
    while (!(I2C1->SR1 & I2C_SR1_SB) && --timeout) { /* spin */ }
    if (!timeout) return HAL_TIMEOUT;

    I2C1->DR = (uint8_t)((dev_addr << 1) | 1); /* Read mode */
    timeout = 10000;
    while (!(I2C1->SR1 & I2C_SR1_ADDR) && --timeout) { /* spin */ }
    if (!timeout) { I2C1->CR1 |= I2C_CR1_STOP; return HAL_TIMEOUT; }

    if (len == 1) {
        I2C1->CR1 &= ~I2C_CR1_ACK; /* NACK for last byte */
        (void)I2C1->SR2;
        I2C1->CR1 |= I2C_CR1_STOP;
        timeout = 10000;
        while (!(I2C1->SR1 & I2C_SR1_RXNE) && --timeout) { /* spin */ }
        data[0] = (uint8_t)I2C1->DR;
    } else {
        I2C1->CR1 |= I2C_CR1_ACK;
        (void)I2C1->SR2;
        for (uint16_t i = 0; i < len; i++) {
            if (i == len - 1) {
                I2C1->CR1 &= ~I2C_CR1_ACK;
                I2C1->CR1 |= I2C_CR1_STOP;
            }
            timeout = 10000;
            while (!(I2C1->SR1 & I2C_SR1_RXNE) && --timeout) { /* spin */ }
            if (!timeout) return HAL_TIMEOUT;
            data[i] = (uint8_t)I2C1->DR;
        }
    }

    return HAL_OK;
}

bool hal_i2c_busy(void) {
    return (I2C1->SR2 & I2C_SR2_BUSY) != 0;
}

/* =========================================================================
 * HAL UART (USART1 for GSM)
 * ========================================================================= */

void hal_uart_init(uint32_t baud) {
    /* Enable USART1 clock */
    RCC_APB2ENR |= RCC_APB2ENR_USART1EN;

    /* PA9 (TX): AF push-pull, 2 MHz (mode=0x2, cnf=0x2 → 0x0A) */
    gpio_set_mode(UART_PORT, UART_TX_PIN, 0x0A);
    /* PA10 (RX): input floating (mode=0x0, cnf=0x1 → 0x04) */
    gpio_set_mode(UART_PORT, UART_RX_PIN, 0x04);

    /* Baud rate: BRR = APB2_CLK / baud */
    USART1->BRR = APB2_HZ / baud;
    /* Enable USART, TX, RX */
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;

    uart_rx_head = 0;
    uart_rx_tail = 0;
}

void hal_uart_send(const uint8_t *data, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        while (!(USART1->SR & USART_SR_TXE)) { /* spin */ }
        USART1->DR = data[i];
    }
    /* Wait for transmission complete */
    while (!(USART1->SR & USART_SR_TC)) { /* spin */ }
}

bool hal_uart_receive_line(uint8_t *buf, uint16_t max_len) {
    uint16_t idx = 0;
    while (uart_rx_tail != uart_rx_head && idx < max_len - 1) {
        uint8_t c = uart_rx_buf[uart_rx_tail];
        uart_rx_tail = (uart_rx_tail + 1) % UART_RX_BUF_SIZE;
        if (c == '\n') {
            buf[idx] = '\0';
            return true;
        }
        if (c != '\r') {
            buf[idx++] = c;
        }
    }
    buf[idx] = '\0';
    return false; /* No complete line available */
}

bool hal_uart_rx_available(void) {
    return uart_rx_head != uart_rx_tail;
}

void hal_uart_flush_rx(void) {
    uart_rx_tail = uart_rx_head;
}

/* USART1 receive ISR (called from vector table) */
void USART1_IRQHandler(void) {
    if (USART1->SR & USART_SR_RXNE) {
        uint8_t c = (uint8_t)USART1->DR;
        uint16_t next = (uart_rx_head + 1) % UART_RX_BUF_SIZE;
        if (next != uart_rx_tail) { /* Buffer not full */
            uart_rx_buf[uart_rx_head] = c;
            uart_rx_head = next;
        }
    }
}

/* =========================================================================
 * HAL Display (I2C LCD/OLED stub — extend for specific display)
 * ========================================================================= */

void hal_display_init(void) {
    /* Display shares I2C1 bus — I2C already initialized */
    /* TODO: Send display-specific init sequence (SSD1306 etc.) */
}

void hal_display_clear(void) {
    /* TODO: Clear display buffer and send to hardware */
}

void hal_display_write_line(uint8_t line, const char *text) {
    (void)line;
    (void)text;
    /* TODO: Write text to display line buffer */
}

void hal_display_present(void) {
    /* TODO: Transfer buffer to display hardware */
}

#endif /* UNIT_TEST */
