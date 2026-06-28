#include "lora_rx_task.h"
#include "lora_tx_task.h"
#include "packet_parser.h"
#include "sx1278.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "LORA_RX";

// Queue handles defined here — extern in other files
QueueHandle_t xRxQueue     = NULL;
QueueHandle_t xTxQueue     = NULL;
QueueHandle_t xUploadQueue = NULL;

// SX1278 handle — shared with lora_tx_task
extern sx1278_t lora;

void lora_rx_task(void *pvParameters) {
    ESP_LOGI(TAG, "LoRa RX task started — Core %d",
             xPortGetCoreID());

    uint8_t  rx_buf[140];
    uint8_t  rx_len = 0;
    int8_t   rssi   = 0;

    while (1) {
        // Wait for packet — 10s timeout then loop
        esp_err_t ret = sx1278_receive(&lora, rx_buf,
                                        &rx_len, &rssi,
                                        10000);

        if (ret == ESP_ERR_TIMEOUT) {
            // Normal — no packet in window
            ESP_LOGD(TAG, "RX timeout — listening again");
            continue;
        }

        if (ret == ESP_ERR_INVALID_CRC) {
            ESP_LOGW(TAG, "CRC error — discarding");
            continue;
        }

        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "RX error: %s",
                     esp_err_to_name(ret));
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        // Null terminate
        if (rx_len >= sizeof(rx_buf))
            rx_len = sizeof(rx_buf) - 1;
        rx_buf[rx_len] = '\0';

        ESP_LOGI(TAG, "RX [%d bytes RSSI=%ddBm]: %s",
                 rx_len, rssi, (char *)rx_buf);

        // Parse packet
        node_data_t node_data = {0};
        ret = packet_parser_parse((char *)rx_buf,
                                   rx_len, &node_data);
        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "Parse failed — discarding");
            continue;
        }

        // Send to processing task via queue
        // Don't block — if queue full, drop oldest
        if (xQueueSend(xRxQueue, &node_data,
                        pdMS_TO_TICKS(50)) != pdTRUE) {
            ESP_LOGW(TAG, "RX queue full — dropping packet");
        }
    }
}