#include "esp_log.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "sx1278.h"
#include "anemometer.h"
#include "node_manager.h"
#include "lora_rx_task.h"
#include "lora_tx_task.h"
#include "processing_task.h"
#include "wifi_upload_task.h"

static const char *TAG = "AGNI_CENTRAL";

// ── SX1278 handle — shared across tasks ──────────────────────
sx1278_t lora;

// ── Central node pins ────────────────────────────────────────
#define CN_MOSI   GPIO_NUM_11
#define CN_MISO   GPIO_NUM_13
#define CN_SCK    GPIO_NUM_12
#define CN_NSS    GPIO_NUM_10
#define CN_RST    GPIO_NUM_7
#define CN_DIO0   GPIO_NUM_15

void app_main(void) {
    ESP_LOGI(TAG, "=== AGNI GUARD Central Node v2.0 ===");
    ESP_LOGI(TAG, "433MHz LoRa | 6-Node Star Network");

    // ── 1. NVS ───────────────────────────────────────────────
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    // ── 2. Node manager ──────────────────────────────────────
    node_manager_init();

    // ── 3. LoRa init ─────────────────────────────────────────
    ESP_ERROR_CHECK(sx1278_init(&lora,
        SPI2_HOST,
        CN_MOSI, CN_MISO, CN_SCK,
        CN_NSS, CN_RST, CN_DIO0));
    ESP_LOGI(TAG, "LoRa OK — 433MHz SF10 BW125kHz");

    // ── 4. Anemometer ────────────────────────────────────────
    anemometer_init();

    // ── 5. Create queues ─────────────────────────────────────
    xRxQueue     = xQueueCreate(RX_QUEUE_DEPTH,
                                 sizeof(node_data_t));
    xTxQueue     = xQueueCreate(TX_QUEUE_DEPTH,
                                 sizeof(ack_msg_t));
    xUploadQueue = xQueueCreate(UPLOAD_QUEUE_DEPTH,
                                 sizeof(upload_msg_t));

    configASSERT(xRxQueue);
    configASSERT(xTxQueue);
    configASSERT(xUploadQueue);

    ESP_LOGI(TAG, "Queues created OK");

    // ── 6. Create FreeRTOS tasks ─────────────────────────────
    // Core 0: LoRa tasks (time critical)
    xTaskCreatePinnedToCore(
        lora_rx_task, "lora_rx",
        4096, NULL, 5, NULL, 0);

    xTaskCreatePinnedToCore(
        lora_tx_task, "lora_tx",
        4096, NULL, 5, NULL, 0);

    // Core 1: Processing and upload (compute heavy)
    xTaskCreatePinnedToCore(
        processing_task, "processing",
        8192, NULL, 3, NULL, 1);

    xTaskCreatePinnedToCore(
        wifi_upload_task, "wifi_upload",
        8192, NULL, 1, NULL, 1);

    ESP_LOGI(TAG, "All tasks created — system running");
    ESP_LOGI(TAG,
             "Core0: lora_rx(p5) lora_tx(p5) | "
             "Core1: processing(p3) wifi_upload(p1)");
}