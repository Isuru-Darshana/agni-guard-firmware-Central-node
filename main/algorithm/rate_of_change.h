#pragma once

#include "node_manager.h"

// ── Thresholds for rapid change detection ────────────────────
// These indicate fire conditions developing quickly
#define RATE_TEMP_ALERT_C_PER_MIN    2.0f   // °C per minute
#define RATE_PM25_ALERT_UG_PER_MIN   50.0f  // µg/m³ per minute
#define RATE_GAS_ALERT_KOhm_PER_MIN  5.0f   // kΩ per minute drop

typedef struct {
    float temp_rate;     // °C per minute
    float pm25_rate;     // µg/m³ per minute
    float gas_rate;      // kΩ per minute (negative = dropping)
    float humidity_rate; // %RH per minute
    bool  rapid_change;  // true if any threshold exceeded
} rate_result_t;

void rate_of_change_compute(const node_data_t *node,
                             float elapsed_minutes,
                             rate_result_t *result);