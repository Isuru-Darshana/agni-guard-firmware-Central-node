#include "risk_score.h"
#include "esp_log.h"
#include <math.h>

static const char *TAG = "RISK";

// ── Clamp helper ─────────────────────────────────────────────
static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

float risk_score_compute(const node_data_t *node,
                          const fusion_result_t *fusion,
                          const rate_result_t *rate) {
    // ── PM2.5 score (0-100) ──────────────────────────────────
    // Normalise against reference max
    float pm_score = clampf(
        (float)node->pm2_5 / PM25_MAX_REF * 100.0f,
        0.0f, 100.0f);

    // ── Gas resistance score (0-100) ─────────────────────────
    // Gas resistance DROPS during fire/smoke
    // gas_ratio = current / baseline
    // Ratio < 1.0 means gas is dropping → score goes up
    float gas_score = 0.0f;
    if (node->gas_baseline > 0.0f &&
        node->bme680_gas > 0.0f) {
        float gas_ratio = node->bme680_gas / node->gas_baseline;
        // Ratio 1.0 = clean air = score 0
        // Ratio 0.1 = 90% drop = score 100
        gas_score = clampf(
            (1.0f - gas_ratio) * 100.0f,
            0.0f, 100.0f);
    }

    // ── Temperature score (0-100) ────────────────────────────
    float temp_rise  = fusion->temp_fused - TEMP_AMBIENT;
    float temp_score = clampf(
        temp_rise / TEMP_MAX_RISE * 100.0f,
        0.0f, 100.0f);

    // ── Humidity score (0-100) — inverse: dry = high risk ────
    // Linear: 80%RH → 0, 30%RH → 100
    float hum_score = clampf(
        (HUM_RAIN_THRESH - fusion->humidity_fused) /
        (HUM_RAIN_THRESH - HUM_FIRE_THRESH) * 100.0f,
        0.0f, 100.0f);

    // ── Weighted risk score ──────────────────────────────────
    float score =
        (pm_score   * WEIGHT_PM)       +
        (gas_score  * WEIGHT_GAS)      +
        (temp_score * WEIGHT_TEMP)     +
        (hum_score  * WEIGHT_HUMIDITY);

    // ── Rapid change boost ───────────────────────────────────
    if (rate->rapid_change) {
        score *= RAPID_CHANGE_BOOST;
        score  = clampf(score, 0.0f, 100.0f);
    }

    ESP_LOGD(TAG,
             "Node%d risk: PM=%.1f Gas=%.1f "
             "Temp=%.1f Hum=%.1f → Score=%.1f%s",
             node->node_id,
             pm_score, gas_score,
             temp_score, hum_score,
             score,
             rate->rapid_change ? " [RAPID+]" : "");

    return score;
}