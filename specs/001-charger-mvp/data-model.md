# Data Model: Autonomous 12V Lead-Acid Battery Charger MVP

**Branch**: `001-charger-mvp` | **Date**: 2026-03-17

All data structures are statically allocated (no `malloc`). Sizes are bounded at compile time. EEPROM-persisted structures include CRC-16 integrity fields.

---

## Entity Definitions

### 1. Charger State (FSM)

The runtime state of the finite state machine. Drives all charging behavior.

| Field | Type | Description |
|-------|------|-------------|
| `current_state` | `charger_state_t` (enum) | Active state — see State Enum below |
| `previous_state` | `charger_state_t` | State before last transition (for diagnostics) |
| `state_entry_tick` | `uint32_t` | System tick at entry to current state |
| `state_timeout_ms` | `uint32_t` | Maximum duration in current state (from profile) |
| `active_fault_mask` | `uint16_t` | Bitmask of all currently active faults |
| `session_active` | `bool` | True if a charge session is in progress |

**State Enum** (`charger_state_t`):

| Value | Name | Entry Condition | Timeout |
|-------|------|-----------------|---------|
| 0 | `STATE_BOOT` | Power-on / watchdog reset | 5 s |
| 1 | `STATE_SELF_TEST` | Boot complete; run diagnostics per FR-051 (ADC plausibility, EEPROM CRC, watchdog-reset detection, GPIO defaults) | 10 s |
| 2 | `STATE_IDLE` | Self-test passed, awaiting user command | None |
| 3 | `STATE_DETECT` | User pressed Start; measuring battery presence | 5 s |
| 4 | `STATE_PRECHECK` | Battery detected; validating polarity, voltage range | 5 s |
| 5 | `STATE_RECOVERY` | Battery voltage < bulk threshold, > min recoverable | Profile: 4 h |
| 6 | `STATE_BULK_CC` | Constant-current charging at max rate | Profile: 12 h |
| 7 | `STATE_ABSORPTION_CV` | Constant-voltage; current tapering | Profile: 8–10 h |
| 8 | `STATE_FLOAT` | Voltage held at float level | None (until maintenance) |
| 9 | `STATE_MAINTENANCE_MONITOR` | Output disabled; periodic voltage check | None (long-term) |
| 10 | `STATE_MAINTENANCE_TOPUP` | Brief output enable to restore float voltage | 30 min |
| 11 | `STATE_FAULT` | Fault active; outputs disabled | None (manual clear) |
| 12 | `STATE_SHUTDOWN` | Safe shutdown sequence | 2 s |

**Transition Rules** (guard → target):

| From | To | Guard Condition |
|------|----|-----------------|
| BOOT | SELF_TEST | Initialization complete |
| SELF_TEST | IDLE | All diagnostics pass |
| SELF_TEST | FAULT | Any diagnostic fails |
| IDLE | DETECT | User Start command + internal battery ≥ min start threshold |
| DETECT | PRECHECK | Battery voltage detected in plausible range |
| DETECT | FAULT | No battery detected (timeout) |
| PRECHECK | RECOVERY | Polarity OK + voltage < bulk threshold + voltage ≥ min recoverable |
| PRECHECK | BULK_CC | Polarity OK + voltage ≥ bulk threshold |
| PRECHECK | FAULT | Reversed polarity / voltage out of range |
| RECOVERY | BULK_CC | Battery voltage ≥ recovery exit threshold |
| RECOVERY | FAULT | Recovery timeout elapsed |
| BULK_CC | ABSORPTION_CV | Battery voltage ≥ absorption voltage (profile) |
| BULK_CC | FAULT | Bulk timeout elapsed |
| ABSORPTION_CV | FLOAT | Current ≤ absorption end current OR absorption timeout |
| ABSORPTION_CV | FAULT | Absorption timeout (no current taper) |
| FLOAT | MAINTENANCE_MONITOR | Float time elapsed or user selects maintenance |
| FLOAT | IDLE | User Stop command |
| MAINTENANCE_MONITOR | MAINTENANCE_TOPUP | Battery voltage < maintenance threshold |
| MAINTENANCE_MONITOR | IDLE | User Stop command |
| MAINTENANCE_TOPUP | MAINTENANCE_MONITOR | Voltage restored to float OR top-up timeout |
| MAINTENANCE_TOPUP | FAULT | Top-up timeout without voltage recovery |
| ANY | FAULT | Any protection violation (OCP, OTP, undervoltage, sensor fault) |
| ANY | SHUTDOWN | Internal battery critically low OR user long-press Stop |
| FAULT | IDLE | Fault condition physically resolved + user acknowledges |

**Validation rules**: Every transition checks `active_fault_mask == 0` before enabling outputs. Timeout guard checked on every main-loop iteration.

---

### 2. Charging Profile

A named parameter set for one battery chemistry. Three instances: flooded, AGM, GEL. Stored in Flash as compiled defaults; EEPROM overrides loaded at startup.

| Field | Type | Unit | Flooded Default | AGM Default | GEL Default |
|-------|------|------|-----------------|-------------|-------------|
| `chemistry` | `battery_chemistry_t` (enum) | — | `CHEM_FLOODED` | `CHEM_AGM` | `CHEM_GEL` |
| `min_recover_mv` | `uint16_t` | mV | 10500 | 10500 | 10500 |
| `recovery_exit_mv` | `uint16_t` | mV | 12000 | 12000 | 12000 |
| `recovery_current_ma` | `uint16_t` | mA | 300 | 300 | 300 |
| `recovery_timeout_s` | `uint32_t` | s | 14400 | 14400 | 14400 |
| `absorption_mv` | `uint16_t` | mV | 14700 | 14500 | 14200 |
| `absorption_end_ma` | `uint16_t` | mA | 90 | 90 | 90 |
| `absorption_timeout_s` | `uint32_t` | s | 36000 | 28800 | 28800 |
| `float_mv` | `uint16_t` | mV | 13800 | 13600 | 13500 |
| `maintenance_thresh_mv` | `uint16_t` | mV | 12800 | 12700 | 12600 |
| `topup_timeout_s` | `uint32_t` | s | 1800 | 1800 | 1800 |
| `bulk_timeout_s` | `uint32_t` | s | 43200 | 43200 | 43200 |
| `temp_comp_mv_per_c` | `int8_t` | mV/°C/cell | −5 | −3 | −4 |
| `max_valid_mv` | `uint16_t` | mV | 15500 | 15500 | 15500 |
| `max_charge_ma` | `uint16_t` | mA | 2000 | 2000 | 2000 |

**Validation rules**: On EEPROM load, every field is range-checked against compiled min/max bounds. Out-of-range → fallback to compiled default for that field + flag calibration fault.

**State transitions affected**: `absorption_mv` gates BULK→ABSORPTION; `absorption_end_ma` and `absorption_timeout_s` gate ABSORPTION→FLOAT; `maintenance_thresh_mv` gates MONITOR→TOPUP.

**Temperature compensation near-limit warning**: At 0 °C, flooded profile: V_adjusted = 14,700 + 6×(−5)×(0−25) = 15,450 mV — only 50 mV below `max_valid_mv` (15,500 mV). Implementations MUST clamp the temperature-compensated voltage to `max_valid_mv − 100 mV` to prevent false invalid-battery faults at low temperatures.

---

### 3. Charge Session

A record of one charge attempt. Created at session start, finalized at session end. Persisted to EEPROM session ring buffer.

| Field | Type | Unit | Description |
|-------|------|------|-------------|
| `session_id` | `uint16_t` | — | Monotonic counter (wraps at 65535) |
| `profile` | `battery_chemistry_t` | — | Selected chemistry for this session |
| `start_voltage_mv` | `uint16_t` | mV | External battery voltage at session start |
| `start_internal_mv` | `uint16_t` | mV | Internal battery voltage at session start |
| `end_voltage_mv` | `uint16_t` | mV | External battery voltage at session end |
| `mah_delivered` | `uint32_t` | mAh | Accumulated charge delivered |
| `stages_visited` | `uint16_t` | bitmask | Bitmask of states entered during session |
| `outcome` | `session_outcome_t` (enum) | — | COMPLETED / USER_STOPPED / FAULT_ABORTED / ENERGY_DEPLETED |
| `fault_code` | `uint16_t` | bitmask | Fault mask at time of abort (0 if COMPLETED) |
| `duration_s` | `uint32_t` | s | Total session wall-clock time |
| `crc` | `uint16_t` | — | CRC-16 of preceding fields |

**Size**: 24 bytes per record (packed). Ring buffer: 16 entries × 24 B = 384 B.

**Write checkpoint**: Written once at session end (or fault-abort). Not written during active charging.

---

### 4. Fault Record

An entry in the fault history ring buffer. Appended on every fault event.

| Field | Type | Unit | Description |
|-------|------|------|-------------|
| `fault_counter` | `uint16_t` | — | Monotonic counter (substitutes for RTC timestamp) |
| `fault_type` | `fault_type_t` (enum) | — | See Fault Type Enum below |
| `trigger_value` | `uint16_t` | mV or mA | Measured value that triggered the fault |
| `state_at_fault` | `charger_state_t` | — | FSM state when fault occurred |
| `crc` | `uint16_t` | — | CRC-16 of preceding fields |

**Fault Type Enum** (`fault_type_t`):

| Value | Name | Trigger |
|-------|------|---------|
| 0 | `FAULT_NONE` | (placeholder) |
| 1 | `FAULT_REVERSE_POLARITY` | Polarity detection failed |
| 2 | `FAULT_SHORT_CIRCUIT` | Current > OCP threshold or voltage collapse under load |
| 3 | `FAULT_OVERTEMPERATURE` | Any temperature sensor > limit |
| 4 | `FAULT_INTERNAL_UNDERVOLT` | Internal battery < min safe threshold |
| 5 | `FAULT_SENSOR_OPEN` | ADC reading indicates open-circuit sensor |
| 6 | `FAULT_SENSOR_SHORT` | ADC reading indicates shorted sensor |
| 7 | `FAULT_SENSOR_RANGE` | ADC reading outside plausible physical range |
| 8 | `FAULT_INVALID_BATTERY` | External voltage outside recoverable/valid range |
| 9 | `FAULT_TIMEOUT` | State timeout elapsed without expected transition |
| 10 | `FAULT_EEPROM_CORRUPT` | CRC mismatch on EEPROM read |
| 11 | `FAULT_CALIBRATION` | Calibration data absent or corrupt |
| 12 | `FAULT_WATCHDOG_RESET` | Logged post-watchdog-recovery |
| 13 | `FAULT_GSM_OFFLINE` | GSM module not responding (non-critical) |

**Size**: 10 bytes per record (packed). Ring buffer: 32 entries × 10 B = 320 B.

**Write checkpoint**: Written immediately on fault event (after outputs disabled per FR-026).

---

### 5. Internal Battery State

Continuously updated estimate of the internal lithium pack. RAM-only (not persisted per-sample; summary in session records).

| Field | Type | Unit | Description |
|-------|------|------|-------------|
| `voltage_mv` | `uint16_t` | mV | Filtered pack voltage |
| `temperature_c` | `int8_t` | °C | Pack temperature (from NTC) |
| `energy_estimate_pct` | `uint8_t` | % | Estimated remaining energy (0–100) |
| `derating_active` | `bool` | — | True if charge current is being derated |
| `derating_max_ma` | `uint16_t` | mA | Current limit imposed by derating (2000 if no derating) |

**Derating Thresholds** (from research):

| Internal Voltage | Action | Max Current |
|------------------|--------|-------------|
| ≥ 11.0 V (example) | Full rate | 2000 mA |
| 10.5–11.0 V | Derate to 75% | 1500 mA |
| 10.0–10.5 V | Derate to 50% | 1000 mA |
| 9.5–10.0 V | Derate to 25% | 500 mA |
| < 9.5 V | Refuse to start / terminate session | 0 mA |

*Note: Exact thresholds depend on the internal lithium pack chemistry and BMS configuration. These are placeholders to be calibrated during hardware integration.*

**Validation rules**: Voltage plausibility: 6.0–16.8 V (typical 2S–4S Li-ion range). Temperature: −20 °C to +60 °C.

---

### 5b. Charger Status (Aggregate View)

Read-only snapshot assembled each main-loop iteration for UI and GSM consumers. RAM-only.

| Field | Type | Description |
|-------|------|-------------|
| `current_state` | `charger_state_t` | Active FSM state |
| `measurements` | `measurements_t` | Latest calibrated/filtered readings |
| `internal_battery` | `internal_battery_t` | Energy estimate and derating status |
| `active_fault_mask` | `uint16_t` | Currently active faults |
| `selected_profile` | `battery_chemistry_t` | Currently selected chemistry |
| `session_active` | `bool` | True if a charge session is in progress |
| `session_mah` | `uint32_t` | mAh delivered in current session (0 if no session) |
| `uptime_s` | `uint32_t` | Seconds since boot |

Referenced by `ui_update(const charger_status_t *status)` and `gsm_send_status(const charger_status_t *status)` in module-interfaces.md.

---

### 6. Device Configuration

Persisted settings loaded at startup. Double-buffered in EEPROM (A/B blocks with version counter).

| Field | Type | Unit | Description |
|-------|------|------|-------------|
| `version` | `uint8_t` | — | Record version (for migration) |
| `selected_profile` | `battery_chemistry_t` | — | Last selected chemistry |
| `cal_vext_gain` | `int16_t` | 1/1000 | External voltage ADC gain calibration |
| `cal_vext_offset` | `int16_t` | mV | External voltage ADC offset calibration |
| `cal_iout_gain` | `int16_t` | 1/1000 | Output current ADC gain calibration |
| `cal_iout_offset` | `int16_t` | mA | Output current ADC offset calibration |
| `cal_vint_gain` | `int16_t` | 1/1000 | Internal voltage ADC gain calibration |
| `cal_vint_offset` | `int16_t` | mV | Internal voltage ADC offset calibration |
| `gsm_report_interval_s` | `uint16_t` | s | GSM status report interval (0 = disabled) |
| `total_sessions` | `uint16_t` | — | Lifetime session counter |
| `total_mah` | `uint32_t` | mAh | Lifetime Ah delivered accumulator |
| `config_checksum` | `uint16_t` | — | CRC-16 of active configuration |
| `crc` | `uint16_t` | — | CRC-16 of this record |

**Size**: ~30 bytes per block. Two blocks (A + B) = 60 B.

**Validation rules**: On load, read both blocks. Use the one with the higher version counter and valid CRC. If both corrupt, fall back to compiled defaults and flag `FAULT_EEPROM_CORRUPT`.

**Write checkpoint**: At session end (update `total_sessions`, `total_mah`); on configuration change (profile selection, calibration); never during active charging.

---

## EEPROM Memory Map

| Address Range | Size | Content | Write Strategy |
|---------------|------|---------|----------------|
| 0x0000–0x001F | 32 B | Config Block A | Double-buffered |
| 0x0020–0x003F | 32 B | Config Block B | Double-buffered |
| 0x0040–0x004F | 16 B | Session counter pool (8 × 2 B rotation) | Address rotation |
| 0x0050–0x005F | 16 B | Ah accumulator pool (4 × 4 B rotation) | Address rotation |
| 0x0060–0x006F | 16 B | Ring buffer head pointers (session + fault) | Rotated every 256 writes |
| 0x0070–0x01EF | 384 B | Session record ring buffer (16 × 24 B) | Circular |
| 0x01F0–0x0330 | 320 B | Fault record ring buffer (32 × 10 B) | Circular |
| 0x0331–0x03FF | ~207 B | Reserved / padding | — |

**Total EEPROM usage**: ~816 B active + 207 B reserved = 1,023 B. Fits in a standard 1 KB or 2 KB I2C EEPROM (e.g., AT24C08, M24C02).

---

## Relationships

```
Device Configuration ──────── 1:1 ────── Charger State (active config)
       │
       └── selected_profile ── 1:1 ──── Charging Profile (one of 3)
                                              │
Charger State ─── drives ─── Charge Session   │ (uses thresholds from)
       │                          │            │
       │                          └── references profile
       │
       ├── monitors ─── Internal Battery State
       │                     │
       │                     └── constrains ── max charge current
       │
       └── logs ─── Fault Record (on fault events)
```

- **Charger State** references the active **Charging Profile** (selected by user, loaded from **Device Configuration**).
- **Charge Session** is created/finalized by the FSM and persisted to EEPROM.
- **Fault Records** are appended by the protection subsystem on any fault.
- **Internal Battery State** is read by the FSM to apply derating and by the UI/GSM for status reporting.
- **Device Configuration** is the single source of truth for calibration and accumulated counters.
