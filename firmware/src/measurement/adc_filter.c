/**
 * adc_filter.c — Median filter, EMA, plausibility, raw bypass
 *
 * Voltage/current: median filter (n=7/5)
 * Temperature: EMA (α=0.15)
 * Plausibility checks on every update.
 * Raw sample access for transient detection.
 */
#include "adc_filter.h"
#include "calibration.h"
#include "hal_adc.h"
#include "charger_config.h"
#include "board_config.h"
#include <string.h>

/* ── Filter state ───────────────────────────────────────────────── */
#define MAX_MEDIAN_WIN 7

typedef struct {
    uint16_t buf[MAX_MEDIAN_WIN];
    uint8_t  idx;
    uint8_t  count;
    uint8_t  window;
} median_state_t;

typedef struct {
    int32_t value;  /* Scaled by EMA_ALPHA_DENOM */
    bool    initialized;
} ema_state_t;

static median_state_t med_vext;
static median_state_t med_iout;
static median_state_t med_vint;
static ema_state_t    ema_temp_board;
static ema_state_t    ema_temp_ext;

static measurements_t current_meas;
static uint16_t       raw_values[ADC_CH_COUNT];
static calibration_t  cal_data;

/* ── Median filter ──────────────────────────────────────────────── */
static void median_init(median_state_t *m, uint8_t window) {
    memset(m, 0, sizeof(*m));
    m->window = window;
}

static void median_push(median_state_t *m, uint16_t val) {
    m->buf[m->idx] = val;
    m->idx = (uint8_t)((m->idx + 1) % m->window);
    if (m->count < m->window) m->count++;
}

static uint16_t median_get(const median_state_t *m) {
    /* Simple insertion sort into temp array, return middle */
    uint16_t sorted[MAX_MEDIAN_WIN];
    uint8_t n = m->count;
    if (n == 0) return 0;

    memcpy(sorted, m->buf, n * sizeof(uint16_t));
    for (uint8_t i = 1; i < n; i++) {
        uint16_t key = sorted[i];
        int8_t j = (int8_t)(i - 1);
        while (j >= 0 && sorted[j] > key) {
            sorted[j + 1] = sorted[j];
            j--;
        }
        sorted[j + 1] = key;
    }
    return sorted[n / 2];
}

/* ── EMA filter ─────────────────────────────────────────────────── */
static void ema_init(ema_state_t *e) {
    e->value = 0;
    e->initialized = false;
}

static int32_t ema_update(ema_state_t *e, int32_t sample) {
    if (!e->initialized) {
        e->value = sample * EMA_ALPHA_DENOM;
        e->initialized = true;
    } else {
        /* value = α * sample + (1-α) * value/DENOM, all scaled by DENOM */
        e->value = (int32_t)(EMA_ALPHA_TEMP * sample +
                   (EMA_ALPHA_DENOM - EMA_ALPHA_TEMP) * (e->value / EMA_ALPHA_DENOM));
    }
    return e->value / EMA_ALPHA_DENOM;
}

/* ── Scaling from raw ADC to engineering units ──────────────────── */
static uint16_t raw_to_vext_mv(uint16_t raw) {
    /* Apply calibration then scale */
    int32_t calibrated = calibration_apply_vext(raw, &cal_data);
    return (uint16_t)((calibrated * VEXT_SCALE_NUM) / VEXT_SCALE_DENOM);
}

static uint16_t raw_to_iout_ma(uint16_t raw) {
    int32_t calibrated = calibration_apply_iout(raw, &cal_data);
    return (uint16_t)((calibrated * IOUT_SCALE_NUM) / IOUT_SCALE_DENOM);
}

static uint16_t raw_to_vint_mv(uint16_t raw) {
    int32_t calibrated = calibration_apply_vint(raw, &cal_data);
    return (uint16_t)((calibrated * VINT_SCALE_NUM) / VINT_SCALE_DENOM);
}

static int8_t raw_to_temp_c(uint16_t raw) {
    /* Simplified NTC linearization: map 0–4095 to −20..+80 °C range */
    int32_t temp = (int32_t)PLAUSIBILITY_TEMP_MIN_C +
                   ((int32_t)raw * (PLAUSIBILITY_TEMP_MAX_C - PLAUSIBILITY_TEMP_MIN_C)) /
                   ADC_MAX_RAW;
    return (int8_t)temp;
}

/* ── Plausibility checking ──────────────────────────────────────── */
static void check_plausibility(void) {
    uint8_t faults = 0;
    bool ok = true;

    if (current_meas.vext_mv > (uint16_t)PLAUSIBILITY_VEXT_MAX_MV) {
        faults |= (1 << ADC_CH_VEXT);
        ok = false;
    }
    if (current_meas.iout_ma > (uint16_t)PLAUSIBILITY_IOUT_MAX_MA) {
        faults |= (1 << ADC_CH_IOUT);
        ok = false;
    }
    if (current_meas.vint_mv < (uint16_t)PLAUSIBILITY_VINT_MIN_MV ||
        current_meas.vint_mv > (uint16_t)PLAUSIBILITY_VINT_MAX_MV) {
        faults |= (1 << ADC_CH_VINT);
        ok = false;
    }
    if (current_meas.temp_board_c < PLAUSIBILITY_TEMP_MIN_C ||
        current_meas.temp_board_c > PLAUSIBILITY_TEMP_MAX_C) {
        faults |= (1 << ADC_CH_TEMP_BOARD);
        ok = false;
    }
    if (current_meas.temp_ext_c < PLAUSIBILITY_TEMP_MIN_C ||
        current_meas.temp_ext_c > PLAUSIBILITY_TEMP_MAX_C) {
        faults |= (1 << ADC_CH_TEMP_EXT);
        ok = false;
    }

    current_meas.plausible = ok;
    current_meas.sensor_fault = faults;
}

/* ── Public API ─────────────────────────────────────────────────── */
void measurement_init(const calibration_t *cal) {
    if (cal) {
        cal_data = *cal;
    } else {
        /* Default calibration: unity gain, zero offset */
        cal_data = (calibration_t){
            .vext_gain = 1000, .vext_offset = 0,
            .iout_gain = 1000, .iout_offset = 0,
            .vint_gain = 1000, .vint_offset = 0,
        };
    }
    median_init(&med_vext, MEDIAN_WINDOW_VOLTAGE);
    median_init(&med_iout, MEDIAN_WINDOW_CURRENT);
    median_init(&med_vint, MEDIAN_WINDOW_VINT);
    ema_init(&ema_temp_board);
    ema_init(&ema_temp_ext);
    memset(&current_meas, 0, sizeof(current_meas));
    memset(raw_values, 0, sizeof(raw_values));
}

void measurement_update(void) {
    /* Read all raw values */
    for (int ch = 0; ch < ADC_CH_COUNT; ch++) {
        raw_values[ch] = hal_adc_read_raw((adc_channel_t)ch);
    }

    /* Feed filters */
    median_push(&med_vext, raw_values[ADC_CH_VEXT]);
    median_push(&med_iout, raw_values[ADC_CH_IOUT]);
    median_push(&med_vint, raw_values[ADC_CH_VINT]);

    /* Convert filtered values to engineering units */
    current_meas.vext_mv = raw_to_vext_mv(median_get(&med_vext));
    current_meas.iout_ma = raw_to_iout_ma(median_get(&med_iout));
    current_meas.vint_mv = raw_to_vint_mv(median_get(&med_vint));

    /* Temperature via EMA */
    int8_t raw_board_c = raw_to_temp_c(raw_values[ADC_CH_TEMP_BOARD]);
    int8_t raw_ext_c   = raw_to_temp_c(raw_values[ADC_CH_TEMP_EXT]);
    current_meas.temp_board_c = (int8_t)ema_update(&ema_temp_board, raw_board_c);
    current_meas.temp_ext_c   = (int8_t)ema_update(&ema_temp_ext, raw_ext_c);

    /* Plausibility */
    check_plausibility();
}

const measurements_t *measurement_get(void) {
    return &current_meas;
}

uint16_t measurement_get_raw(adc_channel_t ch) {
    if (ch < ADC_CH_COUNT) return raw_values[ch];
    return 0;
}
