#include "sensor_fusion.h"
#include "esp_log.h"

static const char *TAG = "FUSION";

void sensor_fusion_compute(const node_data_t *node,
                           fusion_result_t *result) {
    // Weighted average of BME680 and BME280
    // BME680 weighted higher — heat compensated values
    result->temp_fused =
        (node->bme680_temp     * FUSION_WEIGHT_BME680) +
        (node->bme280_temp     * FUSION_WEIGHT_BME280);

    result->humidity_fused =
        (node->bme680_humidity * FUSION_WEIGHT_BME680) +
        (node->bme280_humidity * FUSION_WEIGHT_BME280);

    result->pressure_fused =
        (node->bme680_pressure * FUSION_WEIGHT_BME680) +
        (node->bme280_pressure * FUSION_WEIGHT_BME280);

    ESP_LOGD(TAG,
             "Node%d fusion: T=%.2f°C H=%.2f%% P=%.2fhPa",
             node->node_id,
             result->temp_fused,
             result->humidity_fused,
             result->pressure_fused);
}