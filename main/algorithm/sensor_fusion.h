#pragma once

#include "node_manager.h"

// ── Sensor fusion weights ─────────────────────────────────────
// BME680 is primary (more accurate, closer to fire source)
// BME280 is secondary (backup environmental reference)
#define FUSION_WEIGHT_BME680  0.70f
#define FUSION_WEIGHT_BME280  0.30f

typedef struct {
    float temp_fused;      // °C weighted average
    float humidity_fused;  // %RH weighted average
    float pressure_fused;  // hPa weighted average
} fusion_result_t;

void sensor_fusion_compute(const node_data_t *node,
                           fusion_result_t *result);