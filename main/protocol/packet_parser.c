#include "packet_parser.h"
#include "esp_log.h"
#include <string.h>
#include <stdlib.h>

static const char *TAG = "PARSER";

// CSV: D,nodeID,T680,H680,P680,Gas,T280,H280,P280,
//       PM2.5,PM10,SOC,Voltage,seq,baseline
esp_err_t packet_parser_parse(const char *raw,
                               uint8_t len,
                               node_data_t *out) {
    if (!raw || len == 0 || !out)
        return ESP_ERR_INVALID_ARG;
    if (raw[0] != 'D') {
        ESP_LOGW(TAG, "Not a data packet");
        return ESP_ERR_INVALID_RESPONSE;
    }

    char buf[150];
    if (len >= sizeof(buf)) len = sizeof(buf) - 1;
    memcpy(buf, raw, len);
    buf[len] = '\0';

    char *tok;

    // D
    tok = strtok(buf, ","); if (!tok) goto err;

    // nodeID
    tok = strtok(NULL, ","); if (!tok) goto err;
    out->node_id = (uint8_t)atoi(tok);
    if (out->node_id < 1 || out->node_id > MAX_NODES)
        return ESP_ERR_INVALID_ARG;

    // BME680
    tok = strtok(NULL, ","); if (!tok) goto err;
    out->bme680_temp = strtof(tok, NULL);

    tok = strtok(NULL, ","); if (!tok) goto err;
    out->bme680_humidity = strtof(tok, NULL);

    tok = strtok(NULL, ","); if (!tok) goto err;
    out->bme680_pressure = strtof(tok, NULL);

    tok = strtok(NULL, ","); if (!tok) goto err;
    out->bme680_gas = strtof(tok, NULL);

    // BME280
    tok = strtok(NULL, ","); if (!tok) goto err;
    out->bme280_temp = strtof(tok, NULL);

    tok = strtok(NULL, ","); if (!tok) goto err;
    out->bme280_humidity = strtof(tok, NULL);

    tok = strtok(NULL, ","); if (!tok) goto err;
    out->bme280_pressure = strtof(tok, NULL);

    // PMS7003
    tok = strtok(NULL, ","); if (!tok) goto err;
    out->pm2_5 = (uint16_t)atoi(tok);

    tok = strtok(NULL, ","); if (!tok) goto err;
    out->pm10 = (uint16_t)atoi(tok);

    // Battery
    tok = strtok(NULL, ","); if (!tok) goto err;
    out->battery_soc = (uint8_t)atoi(tok);

    tok = strtok(NULL, ","); if (!tok) goto err;
    out->battery_voltage = strtof(tok, NULL);

    // Sequence
    tok = strtok(NULL, ","); if (!tok) goto err;
    out->sequence = (uint16_t)atoi(tok);

    // Gas baseline
    tok = strtok(NULL, ","); if (!tok) goto err;
    out->gas_baseline = strtof(tok, NULL);

    ESP_LOGD(TAG,
             "Node%d T=%.1f Gas=%.1fkΩ "
             "PM2.5=%d SOC=%d%% Seq=%d",
             out->node_id, out->bme680_temp,
             out->bme680_gas, out->pm2_5,
             out->battery_soc, out->sequence);

    return ESP_OK;

err:
    ESP_LOGE(TAG, "Parse error: '%s'", buf);
    return ESP_ERR_INVALID_RESPONSE;
}