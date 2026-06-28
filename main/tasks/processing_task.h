#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "node_manager.h"
#include "lora_rx_task.h"

// Upload message — sent to wifi_upload_task
typedef struct {
    node_data_t  node;
    fire_stage_t stage;
    float        risk_score;
    float        temp_fused;
    float        humidity_fused;
} upload_msg_t;

void processing_task(void *pvParameters);