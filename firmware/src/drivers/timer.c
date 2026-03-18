/**
 * timer.c — Timer driver for STM32F103 (target build)
 *
 * SysTick at 1ms resolution + IWDG watchdog.
 * In host-test builds, hal_sim_timer.c replaces this.
 */
#ifndef UNIT_TEST

#include "hal_timer.h"
#include "hal_watchdog.h"
#include "board_config.h"

static volatile uint32_t sys_tick_counter;

void hal_timer_init(void) {
    sys_tick_counter = 0;
    /* TODO: Configure SysTick for 1ms at SYSCLK_HZ
     * SysTick_Config(SYSCLK_HZ / SYSTICK_HZ);
     */
}

uint32_t hal_timer_get_tick(void) {
    return sys_tick_counter;
}

void hal_timer_delay_ms(uint32_t ms) {
    uint32_t start = sys_tick_counter;
    while ((sys_tick_counter - start) < ms) {
        /* Busy wait — only used during init */
    }
}

/* SysTick ISR — would be called from vector table */
void SysTick_Handler(void) {
    sys_tick_counter++;
}

/* ── Watchdog (IWDG) ────────────────────────────────────────────── */
static bool watchdog_reset_flag = false;

void hal_watchdog_init(uint32_t timeout_ms) {
    (void)timeout_ms;
    /* TODO: Check RCC_CSR for IWDG reset flag
     * watchdog_reset_flag = (RCC->CSR & RCC_CSR_IWDGRSTF) != 0;
     * RCC->CSR |= RCC_CSR_RMVF;  // clear flags
     *
     * Configure IWDG:
     * IWDG->KR = 0x5555; // unlock
     * IWDG->PR = prescaler for timeout_ms
     * IWDG->RLR = reload value
     * IWDG->KR = 0xAAAA; // reload
     * IWDG->KR = 0xCCCC; // start
     */
}

void hal_watchdog_kick(void) {
    /* IWDG->KR = 0xAAAA; */
}

bool hal_watchdog_was_reset(void) {
    return watchdog_reset_flag;
}

#endif /* !UNIT_TEST */
typedef int _prevent_empty_translation_unit;
