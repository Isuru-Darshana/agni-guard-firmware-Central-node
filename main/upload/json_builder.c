#include "json_builder.h"
#include "node_manager.h"
#include <stdio.h>

void json_builder_build(const upload_msg_t *msg,
                        char *buf,
                        size_t buf_size) {
    const node_data_t *n = &msg->node;

    snprintf(buf, buf_size,
        "{"
        "\"node_id\":%d,"
        "\"seq\":%d,"
        "\"stage\":\"%s\","
        "\"fire_stage\":%d,"
        "\"risk_score\":%.1f,"
        "\"bme680_temp\":%.2f,"
        "\"bme680_humidity\":%.2f,"
        "\"bme680_pressure\":%.2f,"
        "\"bme680_gas\":%.2f,"
        "\"gas_baseline\":%.2f,"
        "\"gas_ratio\":%.3f,"
        "\"bme280_temp\":%.2f,"
        "\"bme280_humidity\":%.2f,"
        "\"bme280_pressure\":%.2f,"
        "\"pm2_5\":%d,"
        "\"pm10\":%d,"
        "\"battery_soc\":%d,"
        "\"battery_voltage\":%.2f,"
        "\"temp_fused\":%.2f,"
        "\"humidity_fused\":%.2f,"
        "\"temp_rate\":%.2f,"
        "\"humidity_rate\":%.2f,"
        "\"pm25_rate\":%.2f,"
        "\"gas_rate\":%.2f"
        "}",
        n->node_id,
        n->sequence,
        STAGE_NAMES[msg->stage],
        (int)msg->stage,
        msg->risk_score,
        n->bme680_temp,
        n->bme680_humidity,
        n->bme680_pressure,
        n->bme680_gas,
        n->gas_baseline,
        n->gas_ratio,
        n->bme280_temp,
        n->bme280_humidity,
        n->bme280_pressure,
        n->pm2_5,
        n->pm10,
        n->battery_soc,
        n->battery_voltage,
        msg->temp_fused,
        msg->humidity_fused,
        n->temp_rate,
        n->humidity_rate,
        n->pm25_rate,
        n->gas_rate
    );
}