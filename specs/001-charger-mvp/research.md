# Research: Autonomous 12V Lead-Acid Battery Charger MVP

**Branch**: `001-charger-mvp` | **Date**: 2026-03-17

All unknowns from the Technical Context have been investigated. This document consolidates decisions, rationale, and rejected alternatives for each research area.

---

## 1. Lead-Acid Battery Charging Voltage Thresholds

**Decision**: Three-stage charging (Bulk CC → Absorption CV → Float) with temperature compensation. Per IEC 60896, manufacturer datasheets (Trojan, Lifeline, Optima), and IEEE standards.

### Threshold Table (12 V nominal, 6 cells)

| Parameter | Flooded | AGM | GEL | Per-Cell Basis |
|-----------|---------|-----|-----|----------------|
| Minimum recoverable voltage | 10.5 V | 10.5 V | 10.5 V | 1.75 V/cell |
| Recovery (precharge) exit | 12.0 V | 12.0 V | 12.0 V | 2.00 V/cell |
| Bulk → Absorption transition | 14.7 V | 14.5 V | 14.2 V | 2.45 / 2.42 / 2.37 V/cell |
| Absorption end current | ≤90 mA (0.005C × 18 Ah) | ≤90 mA | ≤90 mA | — |
| Absorption max duration | 10 h | 8 h | 8 h | Safety timeout |
| Float voltage | 13.8 V | 13.6 V | 13.5 V | 2.30 / 2.27 / 2.25 V/cell |
| Maintenance re-charge threshold | 12.8 V | 12.7 V | 12.6 V | ~2.13 V/cell |
| Maximum valid voltage (reject) | 15.5 V | 15.5 V | 15.5 V | 2.58 V/cell |
| Recovery current | 0.3 A (0.05C–0.1C) | 0.3 A | 0.3 A | Reduced rate |
| Recovery timeout | 4 h | 4 h | 4 h | Safety guard |
| Temp compensation coefficient | −5 mV/°C/cell | −3 mV/°C/cell | −4 mV/°C/cell | Applied to absorption & float |

### Temperature Compensation

- At reference temperature 25 °C, thresholds are as tabulated above.
- For T ≠ 25 °C: `V_adjusted = V_nominal + (6 cells × coeff × (T − 25))`.
- Example (flooded, 35 °C): `14.7 + 6 × (−0.005) × 10 = 14.7 − 0.30 = 14.40 V`.

**Rationale**: Industry-standard three-stage approach. Temperature compensation prevents overcharge in summer and undercharge in winter, extending battery life 20–30%.

**Alternatives considered**:
- Single-stage constant voltage: Rejected — inadequate full charge; slow recovery.
- Two-stage (bulk + float): Rejected — absorption essential for >95% SoC without overheating.
- Static thresholds (no temp compensation): Rejected — violates manufacturer specs.

---

## 2. CRC Algorithm Selection for EEPROM Integrity

**Decision**: CRC-16 (CCITT or Chakravarty polynomial) for all EEPROM records.

| Algorithm | Hamming Distance (≤64 B) | Cost (Cortex-M3) | Verdict |
|-----------|--------------------------|-------------------|---------|
| CRC-8 | 2–4 | ~200 cycles | Insufficient for safety-critical records |
| CRC-16-CCITT | 3–5 | ~400 cycles | Good — widely available, proven |
| CRC-16-Chakravarty | 5–10 | ~400 cycles | Best — optimal polynomial for small payloads per Koopman 2004 |
| CRC-32 | 7+ | ~800–1200 cycles | Overkill for 4–64 B records |

**Rationale**: CRC-16 provides excellent burst error detection for the small record sizes in this system (config: ~32 B, session: ~16 B, fault: ~8 B) at minimal computational cost (~0.4 µs per record at 72 MHz). CRC-16-CCITT is the fallback if a Chakravarty polynomial table is not readily available.

**Alternatives considered**:
- CRC-32: Rejected — 3× computational cost, unjustified for record sizes ≤64 B.
- Simple additive checksum: Rejected — susceptible to multi-bit errors; inadequate for safety-critical data.
- No integrity check: Rejected — violates Constitution Principle VII.

---

## 3. EEPROM Wear-Leveling Strategy

**Decision**: Combined strategy: address rotation for counters, ring buffer for variable-length logs, double-buffered config with version numbers.

### Per-Component Strategy

| Component | Strategy | Write Frequency | Effective Endurance (100k base) |
|-----------|----------|-----------------|--------------------------------|
| Session counter | Circular pool of 8 EEPROM slots; rotate sequentially | 1× per session | 800k sessions (~21 years at 100/year) |
| Ah accumulator | 4 alternating addresses; append increment | 1× per session | 400k sessions (~10 years at 100/year) |
| Fault ring buffer | 32-entry circular buffer; head pointer at rotated address (every 256 writes) | 1–10× per session (rare) | Ring entries never rewritten in place; pointer gets ~25M effective writes |
| Configuration block | Double-buffered (A/B); write inactive copy, then update version counter | ~1× per year | >100M years (negligible) |
| Session records | 16-entry ring buffer; same pattern as fault ring | 1× per session | Same as fault ring |

### Write Budget Summary (10-year lifetime, 100 sessions/year)

| Component | Total Writes (10 yr) | Writes per Cell | Margin vs 100k |
|-----------|---------------------|-----------------|----------------|
| Session counter (8-slot rotation) | 1,000 | 125 | 800× |
| Ah accumulator (4-slot rotation) | 1,000 | 250 | 400× |
| Fault ring (32 entries) | ~5,000 | ~156 | 641× |
| Config block (double-buffered) | ~20 | 10 | 10,000× |

**Rationale**: Simple address rotation is the most effective strategy for small embedded EEPROM. No need for SSD-style wear leveling — the write frequencies are far below endurance limits with even modest rotation.

**Alternatives considered**:
- Single-address for counters: Rejected — burns out in ~3 years at 100 sessions/year.
- Full dynamic wear-leveling: Rejected — unnecessary complexity for this write volume.
- No config double-buffering: Rejected — power loss during write corrupts config.

---

## 4. ADC Filtering Strategies

**Decision**: Median filter (window=7) for voltage and current; exponential weighted moving average (α=0.15) for temperature; raw sample bypass for critical transient detection.

### Filter Configuration

| Channel | Filter | Window/Param | Latency | Memory |
|---------|--------|--------------|---------|--------|
| External battery voltage | Median | n=7 | ~3.5 ms at 2 kHz sample rate | 7 × uint16 = 14 B |
| Charge current | Median | n=5 | ~2.5 ms at 2 kHz sample rate | 5 × uint16 = 10 B |
| Temperature (NTC) | EMA | α=0.15 | ~50 ms effective | 1 × uint16 = 2 B |
| Internal battery voltage | Median | n=5 | ~2.5 ms | 5 × uint16 = 10 B |

### Plausibility Ranges

| Channel | Valid Range | Fault Action |
|---------|------------|--------------|
| External battery voltage | 0 V – 17 V | Sensor fault if outside |
| Charge current | 0 A – 3.0 A | Sensor fault / OCP if > 2.5 A |
| Temperature | −20 °C – +80 °C | Sensor fault if outside |
| ΔI rate | > 0.5 A / 10 ms | Bypass filter → immediate OCP |
| ΔT rate | > 10 °C / 10 ms | Sensor fault (physical impossibility) |

### Transient Override

For short-circuit and overcurrent detection: the raw (unfiltered) ADC sample is also checked against a hard trip threshold on every conversion. If raw current exceeds 3.0 A or raw voltage drops below 2 V under load, the protection system acts immediately without waiting for the filter output. This prevents filter lag from masking critical safety events.

**Rationale**: Median filter eliminates impulse noise from switching transients without introducing the averaging lag of a moving average. EMA is ideal for temperature (slow physical changes, O(1) memory). Raw-sample bypass ensures protection response time is not delayed by any filter.

**Alternatives considered**:
- Simple moving average: Rejected — introduces sinc-function ripple; lag proportional to window size masks transients.
- No filtering: Rejected — ADC noise causes false state transitions.
- Gaussian filter: Rejected — excessive computational cost for marginal benefit on 12-bit ADC.

---

## 5. GSM AT Command Protocol

**Decision**: Non-blocking command queue with per-command timeouts, interrupt-driven response parsing, and periodic probe-based presence detection.

### Command Timeouts

| Command | Purpose | Timeout |
|---------|---------|---------|
| `AT` | Ping / presence detection | 3 s |
| `AT+CREG?` | Network registration check | 10 s |
| `AT+CSQ` | Signal quality query | 5 s |
| `AT+CMGS=...` | Send SMS | 30 s |
| `AT+CMGR=...` | Read SMS | 10 s |
| `AT+CIPSTART` | Open data connection | 30 s |

### Architecture

- **TX**: Main loop enqueues AT command strings into a FIFO (max depth: 4). UART ISR or DMA transmits from FIFO.
- **RX**: UART ISR accumulates bytes into a line buffer. On `\r\n` detection, the line is made available to the main loop via a flag.
- **Main loop**: On each iteration, checks for completed response lines. Matches against expected response patterns (`OK`, `ERROR`, `+CME ERROR`, `+CMGS:`, unsolicited `+CMTI:`, etc.). On timeout expiry: retry once, then mark module offline.
- **Presence detection**: Issue `AT` probe at startup and every 60 s. No response within 3 s = module absent. Module transitions: ABSENT → PROBING → ONLINE → OFFLINE (on timeout).

### Module Removal Handling

- All UART reads have bounded timeouts. No blocking waits.
- If a command times out after 1 retry, the GSM driver marks the module as OFFLINE and stops sending commands until the next periodic probe succeeds.
- Charging logic never waits on GSM. GSM driver failure sets a non-critical fault flag visible on display/logs but has zero impact on charging state machine.

**Rationale**: Non-blocking architecture is mandatory — the main loop runs protection checks every iteration (Constitution Principle IV). UART ISR + flag-based handoff keeps ISR minimal (Constitution Principle, NFR-003). Per-command timeouts from ETSI GSM 07.07 spec prevent indefinite waits.

**Alternatives considered**:
- Blocking UART reads: Rejected — starves main loop; violates safety requirements.
- Single global timeout: Rejected — network operations legitimately take 30 s; false positives with short timeout.
- No presence detection: Rejected — module removal leaves charger in zombie state.

---

## 6. Test Framework Selection

**Decision**: Unity (ThrowTheSwitch.org) for host-side unit tests; CMock for HAL interface mocking; CMake for build orchestration.

### Compatibility

- Unity is pure C89/C99 — fully compatible with C23 compilation (`-std=c23`).
- All C23 features used in production code (designated initializers, `_Bool`, `typeof`, `nullptr`, etc.) compile without conflict.
- Host-side compilation with `gcc` or `clang` on x86/x64.

### Mocking Strategy

- **CMock**: Auto-generates mock implementations from HAL header files. Detects interface changes automatically (new parameters, renamed functions).
- **Manual stubs**: Acceptable for the simplest HAL functions (e.g., `gpio_write()` → spy array). Preferred when CMock overhead is disproportionate.
- **HAL seam**: The `hal/` directory defines pure interface headers. `hal_target.c` implements for STM32; `hal_sim/` provides test doubles.

### Build

```
cmake -B build-test -DBUILD_TESTS=ON
cmake --build build-test
ctest --test-dir build-test
```

**Rationale**: Unity is the standard C unit test framework for embedded — battle-tested from 8-bit AVR to 64-bit x86 for 15+ years. CMock eliminates hand-written mock boilerplate and auto-detects interface drift. CMake provides cross-platform build consistency.

**Alternatives considered**:
- CppUTest: Rejected — C++ dependency introduces language complexity.
- CUnit / Check: Rejected — heavier runtime dependencies (libcheck).
- Target-side testing: Rejected for unit tests — slow iteration, no coverage tools. Acceptable for integration tests only.
