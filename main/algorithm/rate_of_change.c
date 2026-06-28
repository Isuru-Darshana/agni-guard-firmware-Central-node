#include "rate_of_change.h"
#include "esp_log.h"
#include <math.h>

static const char *TAG = "RATE";

void rate_of_change_compute(const node_data_t *node,
                             float elapsed_minutes,
                             rate_result_t *result) {
    if (elapsed_minutes <= 0.0f) {
        result->temp_rate     = 0.0f;
        result->pm25_rate     = 0.0f;
        result->gas_rate      = 0.0f;
        result->humidity_rate = 0.0f;
        result->rapid_change  = false;
        return;
    }

    // Rate = (current - previous) / elapsed_minutes
    result->temp_rate = (node->bme680_temp - node->prev_temp) /
                         elapsed_minutes;

    result->pm25_rate = ((float)node->pm2_5 - node->prev_pm25) /
                         elapsed_minutes;

    // Gas dropping = resistance decreasing = VOC/smoke increasing
    // Negative rate means gas is dropping (bad sign)
    result->gas_rate  = (node->bme680_gas - node->prev_gas) /
                         elapsed_minutes;

    result->humidity_rate = (node->bme680_humidity -
                              node->prev_humidity) /
                             elapsed_minutes;

    // Flag rapid change — any threshold exceeded
    result->rapid_change =
        (result->temp_rate  >  RATE_TEMP_ALERT_C_PER_MIN)  ||
        (result->pm25_rate  >  RATE_PM25_ALERT_UG_PER_MIN) ||
        (result->gas_rate   < -RATE_GAS_ALERT_KOhm_PER_MIN);

    ESP_LOGD(TAG,
             "Node%d rates: dT=%.2f°C/min "
             "dPM=%.1fµg/min dGas=%.2fkΩ/min [%s]",
             node->node_id,
             result->temp_rate,
             result->pm25_rate,
             result->gas_rate,
             result->rapid_change ? "RAPID" : "normal");
}