#include "processing_task.h"
#include "sensor_fusion.h"
#include "rate_of_change.h"
#include "risk_score.h"
#include "fire_stage.h"
#include "node_manager.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "PROCESSING";

// Track last processing time per node for rate of change
static int64_t last_process_us[MAX_NODES] = {0};

void processing_task(void *pvParameters) {
    ESP_LOGI(TAG, "Processing task started — Core %d",
             xPortGetCoreID());

    node_data_t incoming;

    while (1) {
        // Wait for parsed packet from lora_rx_task
        if (xQueueReceive(xRxQueue, &incoming,
                           portMAX_DELAY) != pdTRUE) {
            continue;
        }

        uint8_t nid = incoming.node_id;
        ESP_LOGI(TAG, "Processing Node%d Seq=%d",
                 nid, incoming.sequence);

        // ── Get elapsed time for rate of change ──────────────
        int64_t now_us = esp_timer_get_time();
        float elapsed_min = 0.0f;

        if (last_process_us[nid - 1] > 0) {
            elapsed_min = (float)(now_us -
                          last_process_us[nid - 1]) /
                          60000000.0f;
        }
        last_process_us[nid - 1] = now_us;

        // ── Update node manager ───────────────────────────────
        node_manager_update(&incoming);
        node_data_t *node = node_manager_get(nid);
        if (!node) continue;

        // ── Sensor fusion ─────────────────────────────────────
        fusion_result_t fusion = {0};
        sensor_fusion_compute(node, &fusion);

        // ── Rate of change ────────────────────────────────────
        rate_result_t rate = {0};
        rate_of_change_compute(node, elapsed_min, &rate);

        // Store rates back into node
        node->temp_rate     = rate.temp_rate;
        node->pm25_rate     = rate.pm25_rate;
        node->gas_rate      = rate.gas_rate;
        node->humidity_rate = rate.humidity_rate;

        // ── Gas ratio ─────────────────────────────────────────
        if (node->gas_baseline > 0.0f) {
            node->gas_ratio = node->bme680_gas /
                               node->gas_baseline;
        }

        // ── Risk score ────────────────────────────────────────
        float risk = risk_score_compute(node, &fusion, &rate);
        node->risk_score = risk;

        // ── Fire stage ────────────────────────────────────────
        fire_stage_t stage = fire_stage_determine(risk, node);
        node->fire_stage = stage;

        // ── Print node status ─────────────────────────────────
        ESP_LOGI(TAG,
                 "Node%d → Stage=%s Risk=%.1f "
                 "GasRatio=%.3f PM2.5=%d",
                 nid, STAGE_NAMES[stage],
                 risk, node->gas_ratio, node->pm2_5);

        // ── Send ACK to lora_tx_task ──────────────────────────
        ack_msg_t ack = {
            .node_id = nid,
            .stage   = stage,
            .seq     = incoming.sequence,
        };
        if (xQueueSend(xTxQueue, &ack,
                        pdMS_TO_TICKS(100)) != pdTRUE) {
            ESP_LOGW(TAG, "TX queue full — ACK dropped");
        }

        // ── Send to wifi upload ───────────────────────────────
        upload_msg_t upload = {
            .node          = *node,
            .stage         = stage,
            .risk_score    = risk,
            .temp_fused    = fusion.temp_fused,
            .humidity_fused = fusion.humidity_fused,
        };
        if (xQueueSend(xUploadQueue, &upload,
                        pdMS_TO_TICKS(100)) != pdTRUE) {
            ESP_LOGW(TAG, "Upload queue full — skipping");
        }

        // ── Print all nodes periodically ──────────────────────
        node_manager_print_all();

        // ── Check for timed out nodes ─────────────────────────
        node_manager_check_timeouts();
    }
}