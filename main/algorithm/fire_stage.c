#include "fire_stage.h"
#include "esp_log.h"

static const char *TAG = "FIRE_STAGE";

fire_stage_t fire_stage_determine(float risk_score,
                                   const node_data_t *node) {
    // ── Rain detection — overrides fire stages ────────────────
    // High humidity in both sensors = rain condition
    // Rain means fire risk is essentially zero
    bool rain_humidity =
        (node->bme680_humidity > RAIN_HUMIDITY_THRESH) &&
        (node->bme280_humidity > RAIN_HUMIDITY_THRESH);

    if (rain_humidity) {
        ESP_LOGI(TAG, "Node%d RAIN detected "
                      "(H680=%.1f%% H280=%.1f%%)",
                 node->node_id,
                 node->bme680_humidity,
                 node->bme280_humidity);
        return STAGE_RAIN;
    }

    // ── Risk score based staging ──────────────────────────────
    fire_stage_t stage;

    if (risk_score >= THRESHOLD_CRITICAL) {
        stage = STAGE_CRITICAL;
    } else if (risk_score >= THRESHOLD_ELEVATED) {
        stage = STAGE_ELEVATED;
    } else if (risk_score >= THRESHOLD_ALERT) {
        stage = STAGE_ALERT;
    } else {
        stage = STAGE_NORMAL;
    }

    ESP_LOGI(TAG,
             "Node%d → %s (risk=%.1f)",
             node->node_id,
             STAGE_NAMES[stage],
             risk_score);

    return stage;
}

const char *fire_stage_name(fire_stage_t stage) {
    return STAGE_NAMES[stage];
}

const char *fire_stage_color(fire_stage_t stage) {
    switch (stage) {
        case STAGE_NORMAL:   return "GREEN";
        case STAGE_ALERT:    return "YELLOW";
        case STAGE_ELEVATED: return "ORANGE";
        case STAGE_CRITICAL: return "RED";
        case STAGE_RAIN:     return "BLUE";
        default:             return "UNKNOWN";
    }
}