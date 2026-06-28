#include "lora_tx_task.h"
#include "ack_builder.h"
#include "sx1278.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "LORA_TX";

// Shared SX1278 handle — defined in central_node.c
extern sx1278_t lora;

void lora_tx_task(void *pvParameters) {
    ESP_LOGI(TAG, "LoRa TX task started — Core %d",
             xPortGetCoreID());

    ack_msg_t ack;
    char      ack_str[32];

    while (1) {
        // Wait for ACK message from processing task
        if (xQueueReceive(xTxQueue, &ack,
                           portMAX_DELAY) == pdTRUE) {

            // Build ACK string
            ack_builder_build(ack.node_id, ack.stage,
                               ack.seq,
                               ack_str, sizeof(ack_str));

            // Small delay — let edge node switch to RX mode
            // Edge node: endPacket() → sleep() → receive()
            // Give it 50ms to settle
            vTaskDelay(pdMS_TO_TICKS(50));

            // Transmit ACK
            esp_err_t ret = sx1278_send(
                &lora,
                (const uint8_t *)ack_str,
                (uint8_t)strlen(ack_str));

            if (ret == ESP_OK) {
                ESP_LOGI(TAG, "ACK sent → Node%d "
                              "Stage=%s Seq=%d: '%s'",
                         ack.node_id,
                         STAGE_NAMES[ack.stage],
                         ack.seq,
                         ack_str);
            } else {
                ESP_LOGE(TAG, "ACK TX failed: %s",
                         esp_err_to_name(ret));
            }
        }
    }
}