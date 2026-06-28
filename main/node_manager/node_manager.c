#include "node_manager.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <string.h>

static const char *TAG = "NODE_MGR";

const char *STAGE_NAMES[] = {"NORMAL", "ALERT", "ELEVATED", "CRITICAL", "RAIN"};

// ── Node table ────────────────────────────────────────────────
static node_data_t   nodes[MAX_NODES];
static SemaphoreHandle_t nodes_mutex = NULL;

void node_manager_init(void) {
    memset(nodes, 0, sizeof(nodes));
    for (int i = 0; i < MAX_NODES; i++) {
        nodes[i].node_id    = i + 1;
        nodes[i].active     = false;
        nodes[i].fire_stage = STAGE_NORMAL;
    }
    nodes_mutex = xSemaphoreCreateMutex();
    ESP_LOGI(TAG, "Node manager init — %d slots", MAX_NODES);
}

node_data_t *node_manager_get(uint8_t node_id) {
    if (node_id < NODE_ID_MIN || node_id > NODE_ID_MAX) {
        return NULL;
    }
    return &nodes[node_id - 1];
}

void node_manager_update(const node_data_t *data) {
    if (!data || data->node_id < NODE_ID_MIN ||
        data->node_id > NODE_ID_MAX) return;

    if (xSemaphoreTake(nodes_mutex, pdMS_TO_TICKS(100))
        == pdTRUE) {
        node_data_t *n = &nodes[data->node_id - 1];

        // Save previous values for rate of change
        n->prev_temp     = n->bme680_temp;
        n->prev_pm25     = (float)n->pm2_5;
        n->prev_gas      = n->bme680_gas;
        n->prev_humidity = n->bme680_humidity;

        // Update all fields
        n->node_id         = data->node_id;
        n->active          = true;
        n->last_seen_ms    = xTaskGetTickCount() *
                             portTICK_PERIOD_MS;
        n->sequence        = data->sequence;
        n->bme680_temp     = data->bme680_temp;
        n->bme680_humidity = data->bme680_humidity;
        n->bme680_pressure = data->bme680_pressure;
        n->bme680_gas      = data->bme680_gas;
        n->bme280_temp     = data->bme280_temp;
        n->bme280_humidity = data->bme280_humidity;
        n->bme280_pressure = data->bme280_pressure;
        n->pm2_5           = data->pm2_5;
        n->pm10            = data->pm10;
        n->battery_soc     = data->battery_soc;
        n->battery_voltage = data->battery_voltage;
        n->gas_baseline    = data->gas_baseline;

        xSemaphoreGive(nodes_mutex);
    }
}

bool node_manager_is_active(uint8_t node_id) {
    node_data_t *n = node_manager_get(node_id);
    if (!n) return false;
    return n->active;
}

void node_manager_check_timeouts(void) {
    uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;

    if (xSemaphoreTake(nodes_mutex, pdMS_TO_TICKS(100))
        == pdTRUE) {
        for (int i = 0; i < MAX_NODES; i++) {
            if (nodes[i].active) {
                uint32_t elapsed = now - nodes[i].last_seen_ms;
                if (elapsed > NODE_TIMEOUT_MS) {
                    ESP_LOGW(TAG, "Node %d TIMEOUT (%lus silent)",
                             nodes[i].node_id,
                             (unsigned long)elapsed / 1000);
                    nodes[i].active     = false;
                    nodes[i].fire_stage = STAGE_NORMAL;
                    nodes[i].risk_score = 0.0f;
                }
            }
        }
        xSemaphoreGive(nodes_mutex);
    }
}

uint8_t node_manager_active_count(void) {
    uint8_t count = 0;
    for (int i = 0; i < MAX_NODES; i++) {
        if (nodes[i].active) count++;
    }
    return count;
}

fire_stage_t node_manager_worst_stage(void) {
    fire_stage_t worst = STAGE_NORMAL;
    for (int i = 0; i < MAX_NODES; i++) {
        if (nodes[i].active &&
            nodes[i].fire_stage > worst) {
            worst = nodes[i].fire_stage;
        }
    }
    return worst;
}

void node_manager_print_all(void) {
    ESP_LOGI(TAG, "╔══ Node Status (%d active) ══════════╗",
             node_manager_active_count());
    for (int i = 0; i < MAX_NODES; i++) {
        node_data_t *n = &nodes[i];
        if (n->active) {
            ESP_LOGI(TAG,
                "║ Node%d | Stage=%-8s Risk=%.1f "
                "T=%.1f PM2.5=%d Gas=%.1fkΩ SOC=%d%%",
                n->node_id,
                STAGE_NAMES[n->fire_stage],
                n->risk_score,
                n->bme680_temp,
                n->pm2_5,
                n->bme680_gas,
                n->battery_soc);
        } else {
            ESP_LOGI(TAG, "║ Node%d | INACTIVE", i + 1);
        }
    }
    ESP_LOGI(TAG, "╚════════════════════════════════════╝");
}