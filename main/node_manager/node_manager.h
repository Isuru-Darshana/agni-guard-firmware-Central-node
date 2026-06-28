#pragma once

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

#define MAX_NODES       6
#define NODE_TIMEOUT_MS 300000
#define NODE_ID_MIN     1
#define NODE_ID_MAX     6

typedef enum {
    STAGE_NORMAL   = 0,
    STAGE_ALERT    = 1,
    STAGE_ELEVATED = 2,
    STAGE_CRITICAL = 3,
    STAGE_RAIN     = 4
} fire_stage_t;

extern const char *STAGE_NAMES[];

typedef struct {
    // Identity
    uint8_t  node_id;
    bool     active;
    uint32_t last_seen_ms;
    uint16_t sequence;

    // BME680 — heat compensated + raw gas
    float    bme680_temp;
    float    bme680_humidity;
    float    bme680_pressure;
    float    bme680_gas;

    // BME280
    float    bme280_temp;
    float    bme280_humidity;
    float    bme280_pressure;

    // PMS7003
    uint16_t pm2_5;
    uint16_t pm10;

    // Battery
    uint8_t  battery_soc;
    float    battery_voltage;

    // Calibration
    float    gas_baseline;

    // Computed
    float        risk_score;
    float        gas_ratio;
    fire_stage_t fire_stage;

    // Rate of change
    float    prev_temp;
    float    prev_pm25;
    float    prev_gas;
    float    prev_humidity;
    float    temp_rate;
    float    pm25_rate;
    float    gas_rate;
    float    humidity_rate;
} node_data_t;

void         node_manager_init(void);
node_data_t *node_manager_get(uint8_t node_id);
void         node_manager_update(const node_data_t *data);
bool         node_manager_is_active(uint8_t node_id);
void         node_manager_check_timeouts(void);
uint8_t      node_manager_active_count(void);
fire_stage_t node_manager_worst_stage(void);
void         node_manager_print_all(void);