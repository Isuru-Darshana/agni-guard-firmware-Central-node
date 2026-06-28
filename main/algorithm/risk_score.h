#pragma once

#include "node_manager.h"
#include "sensor_fusion.h"
#include "rate_of_change.h"

// ── Risk score weights ────────────────────────────────────────
// PM2.5:    primary smoke particle indicator
// Gas:      early warning VOC/combustion indicator
// Temp:     heat signature (literature supported)
// Humidity: dryness indicator (inverse relationship)
// Total must equal 1.0
#define WEIGHT_PM       0.50f
#define WEIGHT_GAS      0.25f
#define WEIGHT_TEMP     0.15f
#define WEIGHT_HUMIDITY 0.10f

// ── Normalisation references ──────────────────────────────────
#define PM25_MAX_REF      500.0f  // µg/m³ = 100% PM score
#define TEMP_AMBIENT      28.0f   // °C Sri Lanka baseline
#define TEMP_MAX_RISE     20.0f   // °C rise = 100% temp score
#define HUM_FIRE_THRESH   30.0f   // %RH below this = high risk
#define HUM_RAIN_THRESH   90.0f   // %RH above this = rain override

// ── Rapid change multiplier ───────────────────────────────────
#define RAPID_CHANGE_BOOST 1.25f    // 25% boost if rapid change

float risk_score_compute(const node_data_t *node,
                         const fusion_result_t *fusion,
                         const rate_result_t *rate);