# Tasks: Autonomous 12V Lead-Acid Battery Charger MVP

**Input**: Design documents from `specs/001-charger-mvp/`
**Prerequisites**: plan.md (required), spec.md (required), research.md, data-model.md, contracts/

**Tests**: Included — spec success criterion SC-007 explicitly requires host-side unit tests covering all state transitions and fault scenarios.

**Organization**: Tasks grouped by user story to enable independent implementation and testing.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Which user story this task belongs to (e.g., US1, US2)
- Exact file paths included in descriptions

## Path Conventions

All paths relative to repository root. Firmware source under `firmware/src/`, tests under `tests/`.

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Project directory structure, build system, and target-specific bootstrap.

- [ ] T001 Create firmware directory structure (src/app/, src/drivers/, src/hal/, src/persist/, src/gsm/, src/ui/, src/measurement/, src/config/, startup/, linker/) and test directory structure (tests/unit/, tests/integration/, tests/hal_sim/) per plan.md project structure
- [ ] T002 [P] Create CMakeLists.txt with arm-none-eabi-gcc target build (-std=c23 -Wall -Werror) and gcc host-test build configurations in firmware/CMakeLists.txt
- [ ] T003 [P] Create Makefile with TARGET=stm32f103 (arm-none-eabi-gcc) and test (gcc) build targets in firmware/Makefile
- [ ] T004 [P] Create linker script defining Flash (0x08000000, 128K) and SRAM (0x20000000, 20K) memory regions for STM32F103 in firmware/linker/stm32f103.ld
- [ ] T005 [P] Create ARM Cortex-M3 startup assembly with vector table, Reset_Handler, default HardFault/NMI/MemManage handlers, and .bss/.data init in firmware/startup/startup_stm32f103.s

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Common types, configuration headers, HAL interfaces, test framework, measurement, and DC-DC control — required before ANY user story.

**⚠️ CRITICAL**: No user story work can begin until this phase is complete.

- [ ] T006 Define all shared types per data-model.md: charger_state_t (13 states), battery_chemistry_t (FLOODED/AGM/GEL), fault_type_t (14 fault codes), session_outcome_t enums; measurements_t, internal_battery_t, charger_status_t, charging_profile_t, charge_session_t, fault_record_t, device_config_t, calibration_t structs in firmware/src/config/charger_types.h
- [ ] T007 [P] Define board pin assignments (ADC channel→pin, GPIO function→pin), peripheral mapping (I2C address, UART baud), and clock configuration (72 MHz HSE+PLL) in firmware/src/config/board_config.h
- [ ] T008 [P] Define all named thresholds: protection limits (OCP 3.0A, max valid voltage 15.5V), plausibility ranges (voltage 0–17V, current 0–3A, temp −20–80°C), derating thresholds (5 tiers), timing constants (state timeouts), transient override thresholds (ΔI > 0.5A/10ms) with documented rationale in firmware/src/config/charger_config.h
- [ ] T009 [P] Define compiled default charging profiles for flooded (absorption 14.7V, float 13.8V), AGM (14.5V, 13.6V), and GEL (14.2V, 13.5V) with all per-field values and temperature compensation coefficients per research.md §1 in firmware/src/config/profiles.h
- [ ] T010 Create all HAL interface headers with function declarations and type definitions per contracts/hal-interfaces.md: hal_adc.h (adc_channel_t, init/read_raw/start/ready), hal_gpio.h (gpio_pin_t, init/write/read), hal_i2c.h (hal_status_t, init/write/read/busy), hal_uart.h (init/send/receive_line/rx_available/flush), hal_timer.h (init/get_tick/delay_ms), hal_watchdog.h (init/kick/was_reset), hal_display.h (init/clear/write_line/present) in firmware/src/hal/
- [ ] T011 [P] Setup Unity test framework: vendor Unity source into tests/unity/, create test runner helper, configure host-side test build (gcc -std=c23) in tests/Makefile
- [ ] T012 [P] Create HAL simulation layer with injection and spy functions per contracts/hal-interfaces.md test double strategy: hal_sim_adc.c (set_raw/get_raw per channel), hal_sim_gpio.c (set_input/get_output per pin), hal_sim_i2c.c (simulated EEPROM memory array), hal_sim_uart.c (TX capture/RX injection), hal_sim_timer.c (set_tick/advance_tick) in tests/hal_sim/
- [ ] T013 Implement measurement module: median filter (n=7 for voltage, n=5 for current), EMA (α=0.15 for temperature), plausibility range checks (reject and flag sensor_fault bitmask), raw sample access for transient override, calibration constant application (gain+offset per channel) per research.md §4 and contracts/module-interfaces.md in firmware/src/measurement/adc_filter.c and firmware/src/measurement/calibration.c
- [ ] T014 [P] Implement DC-DC converter control module: dcdc_init (output disabled), dcdc_enable (checks safety_output_permitted as defense-in-depth), dcdc_disable (unconditional, immediate), dcdc_set_target(voltage_mv, current_ma), dcdc_is_enabled per contracts/module-interfaces.md in firmware/src/drivers/dcdc.c
- [ ] T015 [P] Implement ADC driver for STM32F103: init ADC1 with DMA for 5 channels (VEXT, IOUT, VINT, TEMP_BOARD, TEMP_EXT), start_conversion, read_raw, conversion_ready in firmware/src/drivers/adc.c
- [ ] T016 [P] Implement GPIO driver for STM32F103: init all pins to safe defaults (OUTPUT_ENABLE=OFF), read/write for polarity sense, buttons, LEDs per board_config.h pin mapping in firmware/src/drivers/gpio.c
- [ ] T017 [P] Implement timer driver for STM32F103: SysTick at 1ms resolution, get_tick (uint32_t ms), IWDG watchdog init/kick/was_reset in firmware/src/drivers/timer.c
- [ ] T018 [P] Write unit tests for measurement module: median filter eliminates impulse noise, EMA tracks slow changes, plausibility rejects out-of-range readings, transient override bypasses filter on ΔI > threshold, calibration gain+offset applied correctly in tests/unit/test_adc_filter.c

**Checkpoint**: All shared types defined. HAL seam established. Test framework operational. Measurement and DC-DC modules ready. User story implementation can begin.

---

## Phase 3: User Story 1 — Safe Charge of a Stored Motorcycle Battery (Priority: P1) 🎯 MVP

**Goal**: Autonomously charge a 12V lead-acid battery (flooded, AGM, or GEL) through detection → pre-check → bulk CC → absorption CV → float, with correct profile selection and safe stop on command.

**Independent Test**: Connect a partially discharged 12V battery. Verify the charger detects connection, validates polarity, selects the correct profile, progresses through all applicable charge stages, reaches float, and can be stopped at any point with outputs safely disabled.

### Tests for User Story 1

- [ ] T019 [P] [US1] Write unit tests for charging profiles: all three chemistry profiles load correct thresholds, range-check rejects out-of-bounds values, temperature compensation adjusts absorption/float voltage correctly at 0°C/25°C/40°C in tests/unit/test_charging_profile.c
- [ ] T020 [P] [US1] Write unit tests for charger state machine: BOOT→SELF_TEST→IDLE sequence, IDLE→DETECT on start command, DETECT→PRECHECK→BULK_CC→ABSORPTION_CV→FLOAT happy path, timeout guard triggers FAULT from each timed state, stop command from any active state → output disabled + IDLE, invalid transition rejection (e.g., IDLE→BULK_CC) in tests/unit/test_charger_sm.c
- [ ] T021 [P] [US1] Write unit tests for session tracking: mAh accumulation accuracy (current × dt integration), session record encoding matches charge_session_t layout, stages_visited bitmask correctly set per visited state, outcome classification (COMPLETED/USER_STOPPED/FAULT_ABORTED/ENERGY_DEPLETED) in tests/unit/test_session.c

### Implementation for User Story 1

- [ ] T022 [US1] Implement charging profile module: load three compiled-default profiles from profiles.h, profile selection by battery_chemistry_t, temperature compensation calculation (V_adjusted = V_nominal + 6 × coeff × (T − 25)), future EEPROM override hooks (stubs for now) in firmware/src/app/charging_profile.c
- [ ] T023 [US1] Implement charger state machine: FSM engine with all 13 states from data-model.md state enum, transition table with guard conditions, timeout checking (state_entry_tick + state_timeout_ms vs current tick), state entry/exit actions (enable/disable output, set DC-DC target), request_start(profile)/request_stop interface, inject_fault(mask) per contracts/module-interfaces.md in firmware/src/app/charger_sm.c
- [ ] T024 [US1] Implement session tracking module: session_create (capture start voltage, profile, internal voltage), session_accumulate (integrate current × dt each iteration), session_finalize (set end voltage, outcome, duration, calculate stages_visited), session_get_current per data-model.md charge_session_t in firmware/src/app/session.c
- [ ] T025 [US1] Create skeleton main loop: init sequence (hal_gpio_init → hal_adc_init → hal_timer_init → hal_watchdog_init → measurement_init → charger_sm_init), detect watchdog reset at boot via hal_watchdog_was_reset() and log FAULT_WATCHDOG_RESET if true (per FR-051), main loop body (hal_adc_start_conversion → measurement_update → safety_check_stub → energy_mgmt_stub → charger_sm_step → dcdc_set_target → hal_watchdog_kick) in firmware/src/main.c
- [ ] T026 [US1] Implement HAL target layer for STM32F103: wire all HAL interface functions to STM32F1xx register-level peripheral access (ADC1, GPIOA/B/C, I2C1, USART1, SysTick, IWDG) per board_config.h mapping in firmware/src/hal/hal_target.c

**Checkpoint**: Charger detects battery, charges through BULK→ABSORPTION→FLOAT with correct profile thresholds, stops on command. Safety is stubbed (always-pass). Fully testable on host with simulated ADC inputs.

---

## Phase 4: User Story 2 — Fault Detection and Safe Shutdown (Priority: P1)

**Goal**: Detect all fault conditions (reverse polarity, short circuit, overtemperature, internal undervoltage, sensor fault, invalid battery voltage) and immediately disable outputs, record faults, and transition to safe state.

**Independent Test**: Introduce each fault condition via simulated inputs. Verify output disabled, specific fault displayed, no re-enable until condition physically resolved.

### Tests for User Story 2

- [ ] T027 [P] [US2] Write unit tests for safety module: reverse polarity detection (GPIO_POLARITY_SENSE), overcurrent/short-circuit (I > OCP threshold and V collapse), overtemperature (each sensor), internal undervoltage, sensor fault (open/short/range on each ADC channel), multiple simultaneous faults (most critical takes precedence, all recorded), fault clearing (only when underlying condition resolved), verify disable-before-record ordering in tests/unit/test_safety.c

### Implementation for User Story 2

- [ ] T028 [US2] Implement safety module: safety_init (clear fault mask), safety_check (run all protection checks per FR-019–FR-028: polarity via GPIO, OCP via raw current > 3.0A plus filtered > 2.5A, OTP via temperature > limit, undervoltage via internal battery, sensor faults via plausibility bitmask from measurements_t; return fault bitmask), safety_get_fault_mask, safety_clear_fault (verify condition resolved before clearing), safety_output_permitted (fault_mask == 0) per contracts/module-interfaces.md in firmware/src/app/safety.c
- [ ] T029 [US2] Wire safety module into main loop: replace safety_check stub with real safety_check() call; on non-zero return → charger_sm_inject_fault(mask), ensure call order is measurement_update → safety_check → charger_sm_step in firmware/src/main.c
- [ ] T030 [US2] Implement fault handling in charger state machine: ANY→FAULT transition on injected non-zero fault mask (disable output first via dcdc_disable), FAULT state entry action (update display, prepare fault record), FAULT→IDLE transition only when safety_get_fault_mask() == 0 AND user acknowledges in firmware/src/app/charger_sm.c

**Checkpoint**: All safety-detectable fault types (8: reverse polarity, short circuit, overtemperature, internal undervoltage, sensor open/short/range, invalid battery) detected and handled. Output disabled within one main-loop iteration on any fault. Faults clearable only when underlying condition physically resolved. Multiple simultaneous faults handled correctly. Remaining fault types (timeout, EEPROM corrupt, calibration, watchdog reset, GSM offline) are injected by their owning modules in later phases.

---

## Phase 5: User Story 3 — Internal Energy Management and Derating (Priority: P1)

**Goal**: Monitor internal lithium battery, derate charge current proportionally as energy depletes across 5 tiers, refuse to start or terminate sessions when energy is critically low.

**Independent Test**: Simulate internal battery at each derating threshold. Verify current limit applied correctly at each tier. Verify session refused below minimum start threshold. Verify active session terminated at critical level.

### Tests for User Story 3

- [ ] T031 [P] [US3] Write unit tests for energy management: derating curve (5 tiers: ≥11.0V→2000mA, 10.5–11.0V→1500mA, 10.0–10.5V→1000mA, 9.5–10.0V→500mA, <9.5V→0mA), can_start returns false below 9.5V, critical shutdown triggers below threshold, voltage plausibility (6.0–16.8V valid), energy percentage estimation accuracy in tests/unit/test_energy_mgmt.c

### Implementation for User Story 3

- [ ] T032 [US3] Implement energy management module: energy_mgmt_init, energy_mgmt_update (filter internal voltage+temp, compute energy estimate percentage from voltage curve), 5-tier derating curve per data-model.md, energy_mgmt_get_max_current, energy_mgmt_can_start, energy_mgmt_get_state per contracts/module-interfaces.md in firmware/src/app/energy_mgmt.c
- [ ] T033 [US3] Wire energy management into main loop: replace energy_mgmt stub, call energy_mgmt_update() with vint_mv and temp_c from measurements, pass energy_mgmt_get_state() to charger_sm_step(), clamp dcdc_set_target() current to energy_mgmt_get_max_current() in firmware/src/main.c
- [ ] T034 [US3] Add SHUTDOWN state handling: trigger on energy_mgmt critical undervoltage, disable outputs via dcdc_disable(), persist session record if session_active, enter low-power idle (halt non-essential peripherals) in firmware/src/app/charger_sm.c and firmware/src/main.c

**Checkpoint**: Charging current derates proportionally across 5 tiers as internal battery depletes. Session refuses to start below minimum threshold. Active session terminates safely at critical level. No oscillation at tier boundaries due to filtered readings.

---

## Phase 6: User Story 4 — Winter Storage Maintenance (Priority: P2)

**Goal**: Monitor a fully charged battery long-term, deliver brief top-up pulses when voltage drifts below maintenance threshold, achieve 5–10 mA average current equivalent over extended periods.

**Independent Test**: Enter maintenance mode, simulate voltage droop below maintenance_thresh_mv. Verify top-up delivered at bounded current/duration, return to monitoring, average current within 5–10 mA equivalent.

### Tests for User Story 4

- [ ] T035 [P] [US4] Write unit tests for maintenance module: MAINTENANCE_MONITOR→MAINTENANCE_TOPUP on voltage < maintenance_thresh_mv, TOPUP→MONITOR on voltage ≥ float_mv or topup_timeout_s elapsed, topup timeout triggers return (not fault), internal battery energy gate prevents maintenance when depleted, average current equivalent calculation over simulated 24h cycle in tests/unit/test_maintenance.c

### Implementation for User Story 4

- [ ] T036 [US4] Implement maintenance module: periodic voltage sampling at configurable interval (output disabled during monitoring), top-up trigger on voltage < profile.maintenance_thresh_mv, bounded top-up at reduced current until voltage ≥ profile.float_mv or topup_timeout_s elapsed, return to monitoring in firmware/src/app/maintenance.c
- [ ] T037 [US4] Add FLOAT→MAINTENANCE_MONITOR transition (on user selection or auto after float stabilization), MAINTENANCE_MONITOR↔MAINTENANCE_TOPUP transitions with guard conditions and timeouts, MAINTENANCE_MONITOR→IDLE on stop command to charger state machine in firmware/src/app/charger_sm.c
- [ ] T038 [US4] Wire maintenance into main loop: maintenance state handling in FSM step, check energy_mgmt_can_start() before enabling top-up output, apply energy derating to top-up current in firmware/src/main.c

**Checkpoint**: Maintenance mode correctly monitors battery, delivers bounded top-ups when voltage droops, returns to monitoring. Average current equivalent measurable at 5–10 mA over long test cycles.

---

## Phase 7: User Story 5 — Recovery of a Moderately Discharged Battery (Priority: P2)

**Goal**: Detect batteries at low but recoverable voltage (e.g., 10.5–12.0V), charge at reduced recovery current (0.05–0.1C), transition to bulk when exit threshold reached, reject deeply discharged batteries.

**Independent Test**: Connect battery at recovery-range voltage. Verify recovery at profile.recovery_current_ma, transition to bulk on voltage ≥ recovery_exit_mv, rejection below min_recover_mv, timeout enforcement.

### Tests for User Story 5

- [ ] T039 [P] [US5] Write unit tests for recovery stage: PRECHECK→RECOVERY when voltage in [min_recover_mv, recovery_exit_mv), RECOVERY→BULK_CC when voltage ≥ recovery_exit_mv, PRECHECK→FAULT when voltage < min_recover_mv (FAULT_INVALID_BATTERY), RECOVERY→FAULT on recovery_timeout_s, verify reduced current applied during recovery in tests/unit/test_charger_sm.c (extend existing test file)

### Implementation for User Story 5

- [ ] T040 [US5] Implement RECOVERY state logic in charger state machine: entry action sets dcdc_set_target to profile.recovery_current_ma (reduced rate), monitor voltage rise each step, evaluate guard voltage ≥ profile.recovery_exit_mv → transition to BULK_CC, check recovery_timeout_s → FAULT on expiry in firmware/src/app/charger_sm.c
- [ ] T041 [US5] Implement PRECHECK→RECOVERY guard: when polarity OK and voltage ≥ profile.min_recover_mv AND voltage < profile.recovery_exit_mv → enter RECOVERY; when voltage < profile.min_recover_mv → inject FAULT_INVALID_BATTERY and refuse output in firmware/src/app/charger_sm.c

**Checkpoint**: Recovery stage charges depleted batteries at reduced rate. Deeply discharged batteries rejected with FAULT_INVALID_BATTERY. Recovery timeout enforced. Transition to bulk on voltage threshold.

---

## Phase 8: User Story 6 — Local User Interface Feedback (Priority: P2)

**Goal**: Display real-time charging stage, voltage, current, faults, and internal battery status. Handle battery type selection and start/stop via local controls.

**Independent Test**: During each charging stage and fault condition, verify display shows correct state name, measured values, and active faults. Test mode selection cycling and Start/Stop button dispatch.

### Tests for User Story 6

- [ ] T066 [P] [US6] Write unit tests for UI display: state name string table maps all 13 states correctly, voltage formatting (mV→"12.8V"), current formatting (mA→"1.50A"), fault name display for each fault type, internal battery percentage rendering, graceful no-op when hal_display_present() returns false in tests/unit/test_ui_display.c
- [ ] T067 [P] [US6] Write unit tests for UI input: 50ms debounce rejects short glitches, press-edge detection generates exactly one event per press, mode cycling wraps correctly (FLOODED→AGM→GEL→FLOODED), no-op when buttons not responding in tests/unit/test_ui_input.c

### Implementation for User Story 6

- [ ] T042 [P] [US6] Implement display driver for local LCD: hal_display_init, hal_display_clear, hal_display_write_line (line index + text), hal_display_present (detect hardware presence) in firmware/src/drivers/display.c
- [ ] T043 [US6] Implement UI display module: render state name (13 states → string table), external voltage (mV → "12.8V" formatted), charge current (mA → "1.50A"), active fault names, internal battery percentage, selected profile name per FR-030; graceful no-op if hal_display_present() returns false in firmware/src/ui/ui_display.c
- [ ] T044 [US6] Implement UI input module: debounce Start/Stop button (50ms debounce, detect press edge), debounce Mode selector, generate ui_event_t events (UI_EVENT_START, UI_EVENT_STOP, UI_EVENT_MODE_NEXT) per contracts/module-interfaces.md; no-op if buttons not responding in firmware/src/ui/ui_input.c
- [ ] T045 [US6] Wire UI into main loop: call ui_update() with current charger_status_t each iteration, poll ui_get_input() and dispatch UI_EVENT_START→charger_sm_request_start(selected_profile), UI_EVENT_STOP→charger_sm_request_stop(), UI_EVENT_MODE_NEXT→cycle selected profile in firmware/src/main.c

**Checkpoint**: Display shows real-time status for all 13 states and all fault types. Buttons control mode selection and start/stop. UI absence or failure does not affect charging safety or state machine.

---

## Phase 9: User Story 7 — EEPROM Persistence of Configuration, Session Records, and Faults (Priority: P2)

**Goal**: Persist configuration (profile, calibration), session summaries, fault history, and lifetime counters to EEPROM with CRC-16 integrity, wear-leveling, and corruption recovery.

**Independent Test**: Write known data, power-cycle (reload), verify restoration and CRC validation. Deliberately corrupt data, verify fallback to compiled defaults with FAULT_EEPROM_CORRUPT flag.

### Tests for User Story 7

- [ ] T046 [P] [US7] Write unit tests for EEPROM store: CRC-16 compute/validate round-trip, corruption detection (single-bit flip → CRC mismatch → fallback), session ring buffer wrap-around (16 entries), fault ring buffer wrap-around (32 entries), session counter 8-slot address rotation, Ah accumulator 4-slot rotation, double-buffered config swap (write B when A active, bump version, validate higher-version block selected on load), both-blocks-corrupt fallback in tests/unit/test_eeprom_store.c

### Implementation for User Story 7

- [ ] T047 [US7] Implement EEPROM I2C driver: eeprom init, page-aware write (respect page boundaries for AT24Cxx), sequential read, busy polling (acknowledge polling for write completion) in firmware/src/drivers/eeprom.c
- [ ] T048 [US7] Implement EEPROM store core: CRC-16 computation (CCITT polynomial), record_write (serialize + append CRC + hal_i2c_write), record_read (hal_i2c_read + validate CRC + return status), corruption detection and default-fallback logic per research.md §2 in firmware/src/persist/eeprom_store.c
- [ ] T049 [US7] Implement config store: double-buffered A/B blocks at EEPROM addresses 0x0000/0x0020 per data-model.md memory map, persist_init (read both, select valid block with higher version, fallback to defaults if both corrupt), persist_save_config (write inactive block, increment version, update CRC), persist_get_config in firmware/src/persist/config_store.c
- [ ] T050 [US7] Implement session store: 16-entry ring buffer at EEPROM 0x0070–0x01EF, head pointer at 0x0060 with rotation every 256 writes, persist_log_session (encode charge_session_t + CRC, write to next slot, advance head) in firmware/src/persist/session_store.c
- [ ] T051 [US7] Implement fault store: 32-entry ring buffer at EEPROM 0x01F0–0x0330, head pointer at 0x0068 with rotation every 256 writes, persist_log_fault (encode fault_record_t + CRC, write to next slot, advance head) per data-model.md in firmware/src/persist/fault_store.c
- [ ] T052 [US7] Implement counter persistence: 8-slot session counter rotation at EEPROM 0x0040–0x004F, 4-slot Ah accumulator rotation at 0x0050–0x005F, persist_increment_counters (read current slot, increment, write to next slot) per research.md §3 wear-leveling strategy in firmware/src/persist/eeprom_store.c
- [ ] T053 [US7] Wire persistence into main loop and FSM: persist_init() during BOOT (load config+calibration into measurement_init and charging_profile), persist_log_session() on session finalize, persist_log_fault() in FAULT entry action (after dcdc_disable per FR-026), persist_increment_counters() on session end, persist_save_config() on profile change in firmware/src/main.c and firmware/src/app/charger_sm.c

**Checkpoint**: Configuration and calibration survive power cycle. Session and fault history persisted and retrievable via ring buffers. CRC-16 detects corruption. Corrupt data triggers fallback to compiled defaults with FAULT_EEPROM_CORRUPT. All write frequencies within EEPROM endurance budget.

---

## Phase 10: User Story 8 — GSM Remote Status and Fault Notification (Priority: P3)

**Goal**: Send periodic status reports and immediate fault notifications via optional GSM module. Detect module presence/absence without blocking. Charger operates identically with or without module.

**Independent Test**: With GSM installed, verify status reports at configured interval and fault notifications on fault entry. Remove module, verify charger operates identically without errors.

### Tests for User Story 8

- [ ] T054 [P] [US8] Write unit tests for GSM driver and reporting: AT command send via simulated UART, response parsing (OK/ERROR/+CME ERROR/unsolicited), per-command timeout expiry, module presence detection (AT probe → OK within 3s = ONLINE, timeout = ABSENT), offline recovery on probe success, status report message format matches contracts/gsm-protocol.md, fault notification message format matches protocol in tests/unit/test_gsm_commands.c

### Implementation for User Story 8

- [ ] T055 [US8] Implement UART driver for STM32F103: hal_uart_init (USART1 at configured baud), ISR-driven TX (buffer + TXEIE), ISR-driven RX (buffer + RXNEIE + line detection on \r\n), hal_uart_send (non-blocking enqueue), hal_uart_receive_line (flag-based), hal_uart_rx_available, hal_uart_flush_rx in firmware/src/drivers/uart.c
- [ ] T056 [US8] Implement GSM driver: non-blocking AT command queue (FIFO depth 4), response parser (match OK/ERROR/+CME ERROR patterns, handle unsolicited +CMTI), per-command timeouts per research.md §5 (AT=3s, CREG=10s, CMGS=30s), module state machine (ABSENT→PROBING→ONLINE→OFFLINE), AT probe at init and every 60s, retry once on timeout then mark OFFLINE in firmware/src/gsm/gsm_driver.c
- [ ] T057 [US8] Implement GSM report module: format periodic status message (STATE/VBAT/IBAT/VINT/ENERGY/PROFILE/FAULTS/UPTIME fields) and fault notification message (TYPE/VALUE/STATE/VBAT/IBAT/VINT fields) per contracts/gsm-protocol.md outbound formats, enqueue via gsm_driver send in firmware/src/gsm/gsm_report.c
- [ ] T058 [US8] Wire GSM status into main loop: gsm_init() during BOOT, gsm_step() each iteration (process TX/RX, handle timeouts, periodic probe), gsm_send_status() when tick interval ≥ config.gsm_report_interval_s, gsm_send_fault() in FAULT entry action (after persist_log_fault) in firmware/src/main.c

**Checkpoint**: Status reports sent at configured interval when module online. Fault notifications sent immediately on fault events. Module absence detected within 3s, no blocking. Charging behavior identical with or without GSM module.

---

## Phase 11: User Story 9 — GSM Remote Start/Stop Permission (Priority: P3)

**Goal**: Accept remote START/STOP/STATUS commands via GSM SMS. Validate against safety state — remote commands use identical validation path as local buttons. Remote commands cannot override safety protections.

**Independent Test**: Send remote START/STOP in idle, charging, and fault states. Verify START honored only when safe, STOP terminates safely, no command overrides fault state. Verify ACK/REJECTED responses.

### Tests for User Story 9

- [ ] T068 [P] [US9] Write unit tests for GSM command parsing and dispatch: STATUS/START/STOP parsed correctly (case-insensitive), unknown commands silently discarded, START rejected when fault active (returns REJECTED with fault info), START rejected when internal energy insufficient, STOP honored from any active state, ACK response format matches contracts/gsm-protocol.md command response format, multiple commands in sequence processed one-per-iteration in tests/unit/test_gsm_commands.c (extend existing test file)

### Implementation for User Story 9

- [ ] T059 [US9] Implement GSM command parser: parse first word of inbound SMS (STATUS/START/STOP, case-insensitive via toupper comparison), silently discard unknown commands, store parsed command in pending buffer per contracts/gsm-protocol.md inbound commands in firmware/src/gsm/gsm_commands.c
- [ ] T060 [US9] Implement GSM command dispatch and response: gsm_get_pending_command() returns parsed gsm_command_t, format ACK response (BIKECHARGER ACK <verb> / RESULT: OK|REJECTED / REASON: <string> / STATE: <state>) per contracts/gsm-protocol.md command response format, enqueue response via gsm_driver in firmware/src/gsm/gsm_commands.c
- [ ] T061 [US9] Wire GSM commands into main loop: poll gsm_get_pending_command() each iteration; dispatch GSM_CMD_START → charger_sm_request_start(selected_profile) (same validation as UI), GSM_CMD_STOP → charger_sm_request_stop(), GSM_CMD_STATUS → gsm_send_status(); send ACK/REJECTED based on return value in firmware/src/main.c

**Checkpoint**: Remote START/STOP commands work identically to local Start/Stop button. Safety pre-checks enforced on remote START. Fault state correctly blocks remote START with REJECTED response. STATUS query returns current state. No GSM command can override safety decisions per FR-037.

---

## Phase 12: Polish & Cross-Cutting Concerns

**Purpose**: Final integration, documentation, and validation across all user stories.

- [ ] T062 Finalize main loop call order and timing: verify sequence (measurement_update → safety_check → energy_mgmt_update → charger_sm_step → dcdc_set_target → persist checkpoints → ui_update → gsm_step → hal_watchdog_kick), add loop iteration timing measurement, verify worst-case execution time < watchdog timeout in firmware/src/main.c
- [ ] T063 [P] Document EEPROM wear budget: calculate write frequency per data structure (config, session counter, Ah accumulator, session ring, fault ring) over 10-year lifetime at 100 sessions/year, verify all components within 100k endurance with ≥100× margin per FR-046 in specs/001-charger-mvp/eeprom-wear-budget.md
- [ ] T064 [P] Create ADC calibration procedure: document calibration constants (gain+offset per channel), required measurement reference points, procedure to compute and write calibration to EEPROM via debug interface in specs/001-charger-mvp/calibration-procedure.md
- [ ] T065 Run quickstart.md validation: execute host-side test build (cmake -DBUILD_TESTS=ON), run all unit tests (ctest --output-on-failure), verify all pass; execute target build (make TARGET=stm32f103), verify binary size within 128K Flash and 20K SRAM budget
- [ ] T069 [P] Create on-target ADC calibration integration test: apply known reference voltages to each ADC channel, read calibrated values, verify accuracy within ±1% per SC-007 in tests/integration/test_adc_calibration.c
- [ ] T070 [P] Create on-target DC-DC control loop integration test: command specific voltage/current setpoints, measure actual output with external DMM, verify regulation accuracy and enable/disable response time in tests/integration/test_dcdc_control.c
- [ ] T071 [P] Create on-target GSM module integration test: verify AT probe detects module presence, send test SMS via CMGS, parse response, verify timeout handling when module is physically absent in tests/integration/test_gsm_module.c

**Checkpoint**: All modules integrated in correct call order. Main loop timing verified within watchdog budget. All unit tests pass on host. Target binary builds within Flash/SRAM budget. EEPROM wear budget documented. Calibration procedure documented.

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies — start immediately
- **Foundational (Phase 2)**: Depends on Phase 1 completion — **BLOCKS all user stories**
- **User Stories (Phases 3–11)**: All depend on Phase 2 completion
  - P1 stories (US1, US2, US3) should be implemented sequentially in order — US2 extends US1's safety stub, US3 extends the main loop
  - P2 stories (US4, US5, US6, US7) can proceed in parallel after P1 is complete
  - P3 stories (US8, US9) can proceed in parallel after P2 is complete (US9 depends on US8 GSM driver)
- **Polish (Phase 12)**: Depends on all desired user stories

### User Story Dependencies

- **US1 (P1)**: After Phase 2. Creates the FSM and main loop skeleton.
- **US2 (P1)**: After US1. Replaces safety stub with real safety module.
- **US3 (P1)**: After US2. Adds energy management to the main loop.
- **US4 (P2)**: After US1 (extends FSM with maintenance states). Can parallel with US5, US6, US7.
- **US5 (P2)**: After US1 (extends FSM with recovery logic). Can parallel with US4, US6, US7.
- **US6 (P2)**: After US1 (wires UI to FSM). Can parallel with US4, US5, US7.
- **US7 (P2)**: After US2 (needs fault logging). Can parallel with US4, US5, US6.
- **US8 (P3)**: After Phase 2 (independent GSM driver). Can parallel with US9 partially.
- **US9 (P3)**: After US8 (uses GSM driver). Depends on US1 FSM for command dispatch.

### Within Each User Story

1. Tests written first (must fail before implementation)
2. Data structures / configuration before logic
3. Core logic before integration wiring
4. Integration wiring (main.c) last within each story

### Parallel Opportunities per Phase

- **Phase 1**: T002, T003, T004, T005 are all parallelizable
- **Phase 2**: T007–T009 parallel; T010 then T011–T012 parallel; T014–T018 parallel
- **Phase 3**: T019, T020, T021 tests parallel; then T022, T024 parallel
- **Phase 4**: T027 test parallel with other story tests
- **Phase 5**: T031 test parallel with other story tests
- **Phase 6**: T035 test parallel; T036 depends on FSM
- **Phase 7**: T039 test parallel; T040–T041 sequential
- **Phase 8**: T042 parallel with other-phase tasks; T066, T067 tests parallel; T043→T044→T045 sequential
- **Phase 9**: T046 test parallel; T047–T052 implementation sequential (store core before ring buffers)
- **Phase 10**: T054 test parallel; T055–T057 partially parallel (UART before GSM driver)
- **Phase 12**: T063, T064 parallel

---

## Parallel Example: Phase 2 (Foundational)

```text
# Batch 1 — types and config (parallelizable after T006):
T007: board_config.h
T008: charger_config.h
T009: profiles.h

# Batch 2 — HAL headers (sequential, one task):
T010: All HAL interface headers

# Batch 3 — test infra and simulation (parallel):
T011: Unity test framework setup
T012: HAL simulation layer

# Batch 4 — drivers and measurement (parallel):
T013: Measurement module (adc_filter + calibration)
T014: DC-DC control module
T015: ADC driver
T016: GPIO driver
T017: Timer driver
T018: Measurement unit tests
```

## Parallel Example: P2 User Stories (after US1–US3 complete)

```text
# All P2 stories can run in parallel:
Developer A: US4 (Maintenance) — T035–T038
Developer B: US5 (Recovery) — T039–T041
Developer C: US6 (UI) — T042–T045
Developer D: US7 (EEPROM) — T046–T053
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1: Setup
2. Complete Phase 2: Foundational (CRITICAL — blocks all stories)
3. Complete Phase 3: US1 — Safe Charge
4. **STOP AND VALIDATE**: Test US1 independently on host with simulated inputs
5. Deploy to hardware for basic charging verification

### Incremental Delivery

1. Setup + Foundational → Infrastructure ready
2. US1 → Core charging works → **MVP milestone**
3. US2 → Full safety protection → **Safety milestone**
4. US3 → Energy management → **P1 complete**
5. US4 + US5 + US6 + US7 (parallel) → Full feature set → **P2 complete**
6. US8 + US9 → GSM remote → **P3 complete**
7. Polish → Production-ready

### Per-Story Delivery

Each story adds independently testable value:
- After US1: Device can charge batteries (with manual safety oversight)
- After US2: Device is autonomously safe (all faults handled)
- After US3: Device manages its own energy budget
- After US4: Device can maintain batteries long-term
- After US5: Device can rescue moderately discharged batteries
- After US6: User can interact via display and buttons
- After US7: Device remembers history across power cycles
- After US8+US9: Device is remotely monitorable and controllable
