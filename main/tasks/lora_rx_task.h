#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "node_manager.h"

// Queue handles — shared between tasks
extern QueueHandle_t xRxQueue;   // lora_rx → processing
extern QueueHandle_t xTxQueue;   // processing → lora_tx
extern QueueHandle_t xUploadQueue; // processing → wifi_upload

// Queue depths
#define RX_QUEUE_DEPTH      10
#define TX_QUEUE_DEPTH      10
#define UPLOAD_QUEUE_DEPTH  10

// ACK message — sent from processing to lora_tx
typedef struct {
    uint8_t      node_id;
    fire_stage_t stage;
    uint16_t     seq;
} ack_msg_t;

// Task entry point
void lora_rx_task(void *pvParameters);