# EEPROM Wear Budget Analysis

**Component**: AT24C08 (1 KB), 100,000 write-cycle endurance per byte  
**Design life**: 10 years  
**Usage assumption**: 100 charge sessions per year = 1,000 sessions total

---

## Write Frequency Analysis

### 1. Config Block A / B (0x0000–0x003F)

- **Size**: 32 B × 2 blocks = 64 B
- **Write trigger**: Profile change (UI button), calibration update, session end (counter sync)
- **Estimated writes per session**: 2 (start profile + end counter update)
- **Worst-case writes per year**: 100 sessions × 2 = 200
- **10-year total**: 2,000 writes
- **Wear leveling**: Double-buffered A/B — alternates between two blocks
- **Effective writes per address**: 2,000 / 2 = 1,000
- **Endurance margin**: 100,000 / 1,000 = **100×** ✓

### 2. Session Counter Pool (0x0040–0x004F)

- **Size**: 16 B (8 slots × 2 B each)
- **Write trigger**: Once per session end
- **Writes per year**: 100
- **10-year total**: 1,000 writes
- **Wear leveling**: 8-slot address rotation
- **Effective writes per address**: 1,000 / 8 = 125
- **Endurance margin**: 100,000 / 125 = **800×** ✓

### 3. Ah Accumulator Pool (0x0050–0x005F)

- **Size**: 16 B (4 slots × 4 B each)
- **Write trigger**: Once per session end
- **Writes per year**: 100
- **10-year total**: 1,000 writes
- **Wear leveling**: 4-slot address rotation
- **Effective writes per address**: 1,000 / 4 = 250
- **Endurance margin**: 100,000 / 250 = **400×** ✓

### 4. Ring Buffer Head Pointers (0x0060–0x006F)

- **Size**: 16 B
- **Write trigger**: Every session record write + every fault record write
- **Session writes per year**: 100
- **Fault writes per year**: ~200 (worst case, 2 faults per session)
- **10-year total**: 3,000 writes
- **Wear leveling**: Rotated every 256 writes across 16 B region
- **Effective writes per address**: 3,000 / (16 / 2) = 375
- **Endurance margin**: 100,000 / 375 = **267×** ✓

### 5. Session Record Ring Buffer (0x0070–0x01EF)

- **Size**: 384 B (16 entries × 24 B each)
- **Write trigger**: Once per session end (or fault-abort)
- **Writes per year**: 100
- **10-year total**: 1,000 writes
- **Wear leveling**: 16-entry circular buffer
- **Effective writes per address**: 1,000 / 16 = 62.5
- **Endurance margin**: 100,000 / 62.5 = **1,600×** ✓

### 6. Fault Record Ring Buffer (0x01F0–0x0330)

- **Size**: 320 B (32 entries × 10 B each)
- **Write trigger**: On every fault event
- **Estimated faults per session**: 2 (worst case: abort + retry)
- **Writes per year**: 200
- **10-year total**: 2,000 writes
- **Wear leveling**: 32-entry circular buffer
- **Effective writes per address**: 2,000 / 32 = 62.5
- **Endurance margin**: 100,000 / 62.5 = **1,600×** ✓

---

## Summary Table

| Region | 10-yr Writes | Wear Leveling | Writes/Addr | Margin | Status |
|--------|-------------|---------------|-------------|--------|--------|
| Config A/B | 2,000 | 2× double-buffer | 1,000 | 100× | ✓ PASS |
| Session counter | 1,000 | 8-slot rotation | 125 | 800× | ✓ PASS |
| Ah accumulator | 1,000 | 4-slot rotation | 250 | 400× | ✓ PASS |
| Ring head ptrs | 3,000 | 16 B rotation | 375 | 267× | ✓ PASS |
| Session ring | 1,000 | 16-entry circular | 62.5 | 1,600× | ✓ PASS |
| Fault ring | 2,000 | 32-entry circular | 62.5 | 1,600× | ✓ PASS |

**Minimum margin**: 100× (Config blocks) — meets FR-046 requirement of ≥100× margin.

**Overall verdict**: **PASS** — All EEPROM regions are well within endurance limits for a 10-year, 100 sessions/year operational profile.

---

## Assumptions & Notes

1. AT24C08 endurance is specified at 100,000 write cycles per byte (typical 1,000,000).
2. Analysis uses worst-case manufacturer minimum (100k), not typical (1M).
3. Profile changes via UI button are infrequent (< 10/year) — absorbed into config writes.
4. Fault rate of 2 per session is conservative; normal operation has < 0.1 faults/session.
5. If usage exceeds 200 sessions/year, the minimum margin (Config) drops to 50× — still safe with 1M typical endurance.
