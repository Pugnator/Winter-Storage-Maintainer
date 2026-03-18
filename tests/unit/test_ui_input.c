/**
 * test_ui_input.c — Unit tests for UI input module (US6)
 *
 * Covers: 50ms debounce, press-edge detection, mode cycling wrap.
 */
#include "../unity/unity.h"
#include "../../firmware/src/ui/ui_input.h"
#include "../../firmware/src/config/charger_config.h"
#include "../hal_sim/hal_sim_gpio.h"
#include "../hal_sim/hal_sim_timer.h"

void setUp(void) { }
void tearDown(void) { }

static void test_debounce_rejects_short_glitch(void) {
    ui_input_init();
    /* Button not pressed */
    hal_sim_gpio_set_input(GPIO_BTN_START_STOP, true); /* Active low: true = released */
    ui_input_update(0);

    /* Short glitch: button press for < 50ms */
    hal_sim_gpio_set_input(GPIO_BTN_START_STOP, false);
    ui_input_update(10);  /* Only 10ms */
    hal_sim_gpio_set_input(GPIO_BTN_START_STOP, true);
    ui_input_update(20);

    TEST_ASSERT_EQUAL(UI_EVENT_NONE, ui_input_get_event());
}

static void test_press_edge_generates_one_event(void) {
    ui_input_init();
    hal_sim_gpio_set_input(GPIO_BTN_START_STOP, true);
    ui_input_update(0);

    /* Press button */
    hal_sim_gpio_set_input(GPIO_BTN_START_STOP, false);
    ui_input_update(100);
    ui_input_update(160); /* > 50ms debounce */

    ui_event_t evt = ui_input_get_event();
    TEST_ASSERT_EQUAL(UI_EVENT_START, evt);

    /* Second call should return NONE (only one event per press) */
    TEST_ASSERT_EQUAL(UI_EVENT_NONE, ui_input_get_event());
}

static void test_mode_cycling_wraps(void) {
    ui_input_init();
    hal_sim_gpio_set_input(GPIO_BTN_START_STOP, true); /* Released */
    hal_sim_gpio_set_input(GPIO_BTN_MODE, true);       /* Released */
    ui_input_update(0);
    ui_input_update(100); /* Establish stable released state */

    /* Press mode button 3 times: FLOODED → AGM → GEL → FLOODED */
    for (int i = 0; i < 3; i++) {
        uint32_t base = 200 + (uint32_t)i * 400;
        /* Press */
        hal_sim_gpio_set_input(GPIO_BTN_MODE, false);
        ui_input_update(base);
        ui_input_update(base + 60); /* Debounce fires */

        ui_event_t evt = ui_input_get_event();
        TEST_ASSERT_EQUAL(UI_EVENT_MODE_NEXT, evt);

        /* Release and let debounce settle */
        hal_sim_gpio_set_input(GPIO_BTN_MODE, true);
        ui_input_update(base + 100);
        ui_input_update(base + 200); /* Release debounce settles */
    }
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_debounce_rejects_short_glitch);
    RUN_TEST(test_press_edge_generates_one_event);
    RUN_TEST(test_mode_cycling_wraps);
    return UNITY_END();
}
