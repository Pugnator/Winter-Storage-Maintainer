# Contract: Module Interfaces (Inter-Module API)

**Branch**: `001-charger-mvp` | **Date**: 2026-03-17

Defines the public function interfaces between firmware modules. Per Constitution Principle IX (Separation of Concerns), all cross-module interaction goes through these defined interfaces. No shared mutable global state.

---

## Module: safety

Protection logic executed every main-loop iteration.

| Function | Signature | Description |
|----------|-----------|-------------|
| `safety_init` | `void safety_init(void)` | Initialize protection subsystem, clear fault mask |
| `safety_check` | `uint16_t safety_check(const measurements_t *m)` | Run all protection checks against current measurements; return fault bitmask (0 = no faults) |
| `safety_get_fault_mask` | `uint16_t safety_get_fault_mask(void)` | Return the current active fault bitmask |
| `safety_clear_fault` | `bool safety_clear_fault(fault_type_t type, const measurements_t *m)` | Attempt to clear a specific fault; returns true only if the underlying condition is resolved |
| `safety_output_permitted` | `bool safety_output_permitted(void)` | Returns true if no safety faults are active and outputs may be enabled |

**Contract**: `safety_check()` MUST be called on every main-loop iteration before any output-enable decision. Its return value takes absolute precedence over all other logic.

---

## Module: charger_sm

Finite state machine engine.

| Function | Signature | Description |
|----------|-----------|-------------|
| `charger_sm_init` | `void charger_sm_init(void)` | Initialize FSM to STATE_BOOT |
| `charger_sm_step` | `void charger_sm_step(const measurements_t *m, const internal_battery_t *ib, uint32_t tick)` | Execute one FSM step: evaluate guards, perform transition if triggered, execute state actions |
| `charger_sm_get_state` | `charger_state_t charger_sm_get_state(void)` | Return current state |
| `charger_sm_request_start` | `bool charger_sm_request_start(battery_chemistry_t profile)` | Request session start from IDLE; returns false if preconditions not met |
| `charger_sm_request_stop` | `void charger_sm_request_stop(void)` | Request session stop (safe shutdown from any active state) |
| `charger_sm_inject_fault` | `void charger_sm_inject_fault(uint16_t fault_mask)` | Inject fault(s) from safety module; triggers transition to FAULT |

**Contract**: `charger_sm_step()` is called once per main-loop iteration, after `safety_check()`. The FSM never calls HAL functions directly — it sets output requests via `dcdc_set_target()` and reads measurements passed in as parameters.

---

## Module: measurement

ADC reading, filtering, calibration, and plausibility checking.

| Function | Signature | Description |
|----------|-----------|-------------|
| `measurement_init` | `void measurement_init(const calibration_t *cal)` | Initialize filters, load calibration constants |
| `measurement_update` | `void measurement_update(void)` | Read ADC channels, run filters, update `measurements_t` |
| `measurement_get` | `const measurements_t* measurement_get(void)` | Return pointer to current calibrated+filtered measurements |
| `measurement_get_raw` | `uint16_t measurement_get_raw(adc_channel_t ch)` | Return latest raw (unfiltered) ADC value for a channel |

**Struct** `measurements_t`:
```c
typedef struct {
    uint16_t vext_mv;       // External battery voltage (calibrated, filtered)
    uint16_t iout_ma;       // Output current (calibrated, filtered)
    uint16_t vint_mv;       // Internal battery voltage (calibrated, filtered)
    int8_t   temp_board_c;  // Board temperature (filtered)
    int8_t   temp_ext_c;    // External temperature (filtered)
    bool     plausible;     // True if all readings are within plausible ranges
    uint8_t  sensor_fault;  // Bitmask of channels with plausibility failures
} measurements_t;
```

---

## Module: energy_mgmt

Internal lithium battery monitoring and derating.

| Function | Signature | Description |
|----------|-----------|-------------|
| `energy_mgmt_init` | `void energy_mgmt_init(void)` | Initialize energy estimator |
| `energy_mgmt_update` | `void energy_mgmt_update(uint16_t vint_mv, int8_t temp_c)` | Update estimate with latest internal battery reading |
| `energy_mgmt_get_state` | `const internal_battery_t* energy_mgmt_get_state(void)` | Return current internal battery state |
| `energy_mgmt_get_max_current` | `uint16_t energy_mgmt_get_max_current(void)` | Return maximum permitted charge current after derating (mA) |
| `energy_mgmt_can_start` | `bool energy_mgmt_can_start(void)` | Returns true if internal energy is sufficient to start a session |

---

## Module: persist

EEPROM read/write with CRC integrity, wear-leveling, and corruption recovery.

| Function | Signature | Description |
|----------|-----------|-------------|
| `persist_init` | `bool persist_init(void)` | Load configuration from EEPROM; return false if corrupt (defaults loaded) |
| `persist_get_config` | `const device_config_t* persist_get_config(void)` | Return pointer to active configuration |
| `persist_save_config` | `bool persist_save_config(const device_config_t *cfg)` | Write configuration to EEPROM (double-buffered swap) |
| `persist_log_session` | `void persist_log_session(const charge_session_t *s)` | Append session record to ring buffer |
| `persist_log_fault` | `void persist_log_fault(const fault_record_t *f)` | Append fault record to ring buffer |
| `persist_increment_counters` | `void persist_increment_counters(uint16_t mah)` | Update session count and Ah accumulator (rotated addresses) |

**Contract**: `persist_log_fault()` is called only after outputs are disabled (FR-026). All write functions are non-blocking (EEPROM write completes in ≤5 ms for page writes).

---

## Module: dcdc

DC-DC converter setpoint control.

| Function | Signature | Description |
|----------|-----------|-------------|
| `dcdc_init` | `void dcdc_init(void)` | Initialize converter in disabled state |
| `dcdc_enable` | `void dcdc_enable(void)` | Enable output stage (only if safety permits) |
| `dcdc_disable` | `void dcdc_disable(void)` | Disable output stage immediately |
| `dcdc_set_target` | `void dcdc_set_target(uint16_t voltage_mv, uint16_t current_ma)` | Set voltage/current setpoint for CC/CV regulation |
| `dcdc_is_enabled` | `bool dcdc_is_enabled(void)` | Returns true if output stage is currently active |

**Contract**: `dcdc_enable()` checks `safety_output_permitted()` internally as a defense-in-depth measure. `dcdc_disable()` is unconditional and immediate.

---

## Module: gsm

GSM communication (optional module).

| Function | Signature | Description |
|----------|-----------|-------------|
| `gsm_init` | `void gsm_init(void)` | Probe for GSM module; set state to ONLINE or ABSENT |
| `gsm_step` | `void gsm_step(uint32_t tick)` | Process pending TX/RX, handle timeouts, periodic probe |
| `gsm_is_online` | `bool gsm_is_online(void)` | Returns true if module is responding |
| `gsm_send_status` | `void gsm_send_status(const charger_status_t *status)` | Enqueue periodic status report |
| `gsm_send_fault` | `void gsm_send_fault(const fault_record_t *f)` | Enqueue fault notification |
| `gsm_get_pending_command` | `bool gsm_get_pending_command(gsm_command_t *cmd)` | Returns true if an inbound command is available; fills `cmd` |

**Contract**: All GSM functions are non-blocking. If the module is absent, all functions are no-ops. `gsm_step()` is called once per main-loop iteration. The GSM module never directly modifies charger state — inbound commands are returned via `gsm_get_pending_command()` for the main loop to validate and dispatch.

---

## Module: ui

Local user interface (display + buttons).

| Function | Signature | Description |
|----------|-----------|-------------|
| `ui_init` | `void ui_init(void)` | Initialize display and input hardware |
| `ui_update` | `void ui_update(const charger_status_t *status)` | Refresh display with current status |
| `ui_get_input` | `ui_event_t ui_get_input(void)` | Return pending user input event (button press, mode change) or UI_EVENT_NONE |

**Struct** `ui_event_t` (enum): `UI_EVENT_NONE`, `UI_EVENT_START`, `UI_EVENT_STOP`, `UI_EVENT_MODE_NEXT`.

*Note*: `UI_EVENT_MODE_PREV` is intentionally omitted — the MVP uses single-button forward-only mode cycling (FLOODED→AGM→GEL→FLOODED). A backward-cycling event may be added in a future revision if hardware provides a second mode button.

**Contract**: UI module failure (display not present) does not affect `charger_sm` or `safety`. The main loop calls `ui_update()` and `ui_get_input()` unconditionally; if hardware is absent, these are no-ops.
