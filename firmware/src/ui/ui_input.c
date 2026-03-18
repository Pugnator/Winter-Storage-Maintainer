/**
 * ui_input.c — Button debounce and event generation
 *
 * Start/Stop button: GPIO_BTN_START_STOP (active low)
 * Mode button: GPIO_BTN_MODE (active low)
 * Debounce: UI_DEBOUNCE_MS (50ms)
 *
 * Generates exactly one event per press edge.
 */
#include "ui_input.h"
#include "hal/hal_gpio.h"
#include "config/charger_config.h"

typedef struct {
    gpio_pin_t pin;
    bool       last_raw;
    bool       stable;
    uint32_t   last_change_tick;
    bool       edge_detected;
} button_t;

static button_t btn_start;
static button_t btn_mode;
static ui_event_t pending_event;

static void button_init(button_t *b, gpio_pin_t pin) {
    b->pin = pin;
    b->last_raw = true;     /* Released (active-low) */
    b->stable = true;
    b->last_change_tick = 0;
    b->edge_detected = false;
}

static void button_update(button_t *b, uint32_t tick) {
    bool raw = hal_gpio_read(b->pin);

    if (raw != b->last_raw) {
        b->last_change_tick = tick;
        b->last_raw = raw;
    }

    /* Debounce: accept new state after UI_DEBOUNCE_MS stable */
    if ((tick - b->last_change_tick) >= UI_DEBOUNCE_MS) {
        if (b->last_raw != b->stable) {
            bool prev_stable = b->stable;
            b->stable = b->last_raw;
            /* Detect press edge: transition to pressed (active-low = false) */
            if (prev_stable && !b->stable) {
                b->edge_detected = true;
            }
        }
    }
}

static bool button_pressed(button_t *b) {
    if (b->edge_detected) {
        b->edge_detected = false;
        return true;
    }
    return false;
}

void ui_input_init(void) {
    button_init(&btn_start, GPIO_BTN_START_STOP);
    button_init(&btn_mode, GPIO_BTN_MODE);
    pending_event = UI_EVENT_NONE;
}

void ui_input_update(uint32_t tick) {
    button_update(&btn_start, tick);
    button_update(&btn_mode, tick);

    /* Prioritize start/stop over mode */
    if (button_pressed(&btn_start)) {
        pending_event = UI_EVENT_START;
    } else if (button_pressed(&btn_mode)) {
        pending_event = UI_EVENT_MODE_NEXT;
    }
}

ui_event_t ui_input_get_event(void) {
    ui_event_t evt = pending_event;
    pending_event = UI_EVENT_NONE;
    return evt;
}
