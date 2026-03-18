# ADC Calibration Procedure

**Target**: STM32F103 12-bit ADC with external measurement circuits  
**Channels**: VEXT (external battery voltage), IOUT (charge current), VINT (internal battery voltage)

---

## Overview

Each ADC channel is calibrated with a **gain** and **offset** pair:

```
calibrated_value = (raw_adc × gain / 1000) + offset
```

- `gain`: Stored as integer in units of 1/1000 (e.g., 1000 = 1.000×, 1050 = 1.050×)
- `offset`: Stored as signed integer in physical units (mV or mA)

Calibration constants are stored in the device configuration block in EEPROM and loaded at boot via `config_store_load()`.

---

## Required Equipment

1. **Bench power supply** with known output voltage (±0.1% accuracy or better)
2. **Electronic load** or precision resistor for current measurement
3. **Reference multimeter** (calibrated, ≥4½ digits)
4. **Debug interface** (SWD via ST-Link V2 + OpenOCD)
5. **Optional**: Serial/SWO console for reading raw ADC values

---

## Channel Calibration

### VEXT — External Battery Voltage

**Reference points**: Two-point calibration at low and high ends of operating range.

| Step | Action | Target |
|------|--------|--------|
| 1 | Connect bench supply to battery input terminals | — |
| 2 | Set supply to **10.0 V** (low reference) | — |
| 3 | Read raw ADC value `raw_low` and multimeter reading `ref_low` | ≈10,000 mV |
| 4 | Set supply to **15.0 V** (high reference) | — |
| 5 | Read raw ADC value `raw_high` and multimeter reading `ref_high` | ≈15,000 mV |
| 6 | Compute gain and offset (see Calculation below) | — |

### IOUT — Output Charge Current

**Reference points**: Two-point calibration using known load.

| Step | Action | Target |
|------|--------|--------|
| 1 | Connect battery (or dummy load) to output | — |
| 2 | Command DC-DC to output **500 mA** | — |
| 3 | Read raw ADC value `raw_low` and multimeter reading `ref_low` | ≈500 mA |
| 4 | Command DC-DC to output **2000 mA** | — |
| 5 | Read raw ADC value `raw_high` and multimeter reading `ref_high` | ≈2000 mA |
| 6 | Compute gain and offset | — |

### VINT — Internal Battery Voltage

**Reference points**: Two-point calibration.

| Step | Action | Target |
|------|--------|--------|
| 1 | Connect supply to internal battery connector | — |
| 2 | Set supply to **9.0 V** (low reference) | — |
| 3 | Read raw ADC value `raw_low` and multimeter reading `ref_low` | ≈9,000 mV |
| 4 | Set supply to **14.0 V** (high reference) | — |
| 5 | Read raw ADC value `raw_high` and multimeter reading `ref_high` | ≈14,000 mV |
| 6 | Compute gain and offset | — |

---

## Gain / Offset Calculation

Given two calibration points:
- (raw_low, ref_low) and (raw_high, ref_high)

Using the default uncalibrated conversion factor `raw_to_mv()` from `adc_filter.c`:

```
uncal_low  = raw_to_mv(raw_low)    # uncalibrated mV from raw
uncal_high = raw_to_mv(raw_high)   # uncalibrated mV from raw

gain  = (ref_high - ref_low) × 1000 / (uncal_high - uncal_low)
offset = ref_low - (uncal_low × gain / 1000)
```

**Example** (VEXT channel):
- raw_low = 2048, uncal_low = 10000 mV, ref_low = 10050 mV
- raw_high = 3072, uncal_high = 15000 mV, ref_high = 14980 mV

```
gain  = (14980 - 10050) × 1000 / (15000 - 10000) = 4930000 / 5000 = 986
offset = 10050 - (10000 × 986 / 1000) = 10050 - 9860 = 190 mV
```

---

## Writing Calibration to EEPROM

### Via Debug Interface (OpenOCD)

1. Halt the MCU
2. Write calibration values to the `device_config_t` struct in RAM
3. Call `config_store_save()` to persist to EEPROM
4. Resume the MCU — new calibration active on next boot

### Via Firmware Calibration Mode (Future)

A dedicated calibration command (e.g., via GSM `CAL` command) could automate:
1. Apply known reference inputs
2. Read raw ADC values
3. Compute gain/offset
4. Write to EEPROM
5. Verify by re-reading calibrated values

---

## Verification

After writing calibration constants:

1. Apply reference voltage at each calibration point
2. Read calibrated measurement from `measurement_get()`
3. Verify: |calibrated - reference| < ±1% of full-scale

| Channel | Full Scale | ±1% Tolerance |
|---------|------------|---------------|
| VEXT | 15,500 mV | ±155 mV |
| IOUT | 3,000 mA | ±30 mA |
| VINT | 16,800 mV | ±168 mV |

---

## Default (Uncalibrated) Values

If no calibration data is stored in EEPROM, firmware uses:

| Constant | Default | Meaning |
|----------|---------|---------|
| `cal_vext_gain` | 1000 | 1.000× (unity gain) |
| `cal_vext_offset` | 0 | No offset |
| `cal_iout_gain` | 1000 | 1.000× |
| `cal_iout_offset` | 0 | No offset |
| `cal_vint_gain` | 1000 | 1.000× |
| `cal_vint_offset` | 0 | No offset |

These defaults assume the PCB resistor dividers and current sense circuits are perfectly matched to the ADC range — which they won't be. **Calibration is required before first use.**
