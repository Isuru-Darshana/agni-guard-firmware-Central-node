#pragma once

#include "driver/gpio.h"
#include "esp_err.h"
#include <stdint.h>

// ── Pin definition ────────────────────────────────────────────
// Fine Offset anemometer — digital pulse output
// GPIO4 — digital input, internal pull-up
#define ANEMOMETER_PIN      GPIO_NUM_4

// ── Calibration ───────────────────────────────────────────────
// From datasheet: 1 pulse/second = 2.4 km/h
// Measurement window: 3 seconds for stability
#define ANEMOMETER_KMH_PER_HZ   2.4f
#define ANEMOMETER_SAMPLE_MS    3000

// ── Wind direction labels (for display) ──────────────────────
// Not measured by this sensor — placeholder
#define WIND_DIR_UNKNOWN    "---"

typedef struct {
    float    speed_kmh;     // km/h
    float    speed_ms;      // m/s
    uint32_t pulse_count;   // raw pulses in sample window
} anemometer_data_t;

esp_err_t anemometer_init(void);
esp_err_t anemometer_read(anemometer_data_t *data);