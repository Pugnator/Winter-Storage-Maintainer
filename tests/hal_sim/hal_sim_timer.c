/**
 * hal_sim_timer.c — Simulated tick/timer for host-side testing
 */
#include "hal_timer.h"
#include "hal_watchdog.h"
#include <stdbool.h>

static uint32_t sim_tick = 0;
static bool     sim_watchdog_was_reset = false;
static uint32_t sim_watchdog_timeout = 500;
static uint32_t sim_watchdog_last_kick = 0;

/* ── hal_timer interface ────────────────────────────────────────── */
void hal_timer_init(void) {
    sim_tick = 0;
}

uint32_t hal_timer_get_tick(void) {
    return sim_tick;
}

void hal_timer_delay_ms(uint32_t ms) {
    sim_tick += ms;
}

/* ── hal_watchdog interface ─────────────────────────────────────── */
void hal_watchdog_init(uint32_t timeout_ms) {
    sim_watchdog_timeout = timeout_ms;
    sim_watchdog_last_kick = sim_tick;
}

void hal_watchdog_kick(void) {
    sim_watchdog_last_kick = sim_tick;
}

bool hal_watchdog_was_reset(void) {
    return sim_watchdog_was_reset;
}

/* ── Injection / spy ────────────────────────────────────────────── */
void hal_sim_timer_set_tick(uint32_t tick) {
    sim_tick = tick;
}

void hal_sim_timer_advance_tick(uint32_t delta) {
    sim_tick += delta;
}

uint32_t hal_sim_timer_get_tick(void) {
    return sim_tick;
}

void hal_sim_watchdog_set_was_reset(bool was_reset) {
    sim_watchdog_was_reset = was_reset;
}
