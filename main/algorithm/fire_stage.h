#pragma once

#include "node_manager.h"
#include "risk_score.h"

// ── Risk score thresholds ─────────────────────────────────────
// Tuned based on your field test results at Kundasale
// PM2.5 observed 80-154x baseline during controlled burns
#define THRESHOLD_ALERT     25.0f   // risk > 25 → ALERT
#define THRESHOLD_ELEVATED  50.0f   // risk > 50 → ELEVATED
#define THRESHOLD_CRITICAL  75.0f   // risk > 75 → CRITICAL

// ── Rain detection thresholds ────────────────────────────────
// High humidity + pressure drop = rain likely
#define RAIN_HUMIDITY_THRESH  90.0f  // %RH
#define RAIN_PRESSURE_DROP    2.0f   // hPa drop from baseline

fire_stage_t fire_stage_determine(float risk_score,
                                   const node_data_t *node);

const char  *fire_stage_name(fire_stage_t stage);
const char  *fire_stage_color(fire_stage_t stage);