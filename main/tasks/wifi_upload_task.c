#include "wifi_upload_task.h"
#include "json_builder.h"
#include "google_sheets.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "freertos/event_groups.h"

static const char *TAG = "WIFI_UPLOAD";

// WiFi credentials — update for your network
#define WIFI_SSID      "YOUR_WIFI_NAME"
#define WIFI_PASSWORD  "YOUR_WIFI_PASSWORD"
#define WIFI_RETRY_MAX 5

static EventGroupHandle_t wifi_event_group;
static int                wifi_retry_count = 0;
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

// ── WiFi event handler ────────────────────────────────────────
static void wifi_event_handler(void *arg,
                                esp_event_base_t event_base,
                                int32_t event_id,
                                void *event_data) {
    if (event_base == WIFI_EVENT &&
        event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (wifi_retry_count < WIFI_RETRY_MAX) {
            esp_wifi_connect();
            wifi_retry_count++;
            ESP_LOGW(TAG, "WiFi reconnect attempt %d/%d",
                     wifi_retry_count, WIFI_RETRY_MAX);
        } else {
            xEventGroupSetBits(wifi_event_group,
                               WIFI_FAIL_BIT);
        }
    } else if (event_base == IP_EVENT &&
               event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)
                                    event_data;
        ESP_LOGI(TAG, "WiFi connected — IP: " IPSTR,
                 IP2STR(&event->ip_info.ip));
        wifi_retry_count = 0;
        xEventGroupSetBits(wifi_event_group,
                           WIFI_CONNECTED_BIT);
    }
}

// ── WiFi init ─────────────────────────────────────────────────
static esp_err_t wifi_init(void) {
    wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID,
        &wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP,
        &wifi_event_handler, NULL, NULL));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid     = WIFI_SSID,
            .password = WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA,
                                         &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_connect());

    // Wait for connection
    EventBits_t bits = xEventGroupWaitBits(
        wifi_event_group,
        WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
        pdFALSE, pdFALSE,
        pdMS_TO_TICKS(10000));

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "WiFi connected to '%s'", WIFI_SSID);
        return ESP_OK;
    }

    ESP_LOGE(TAG, "WiFi connection failed");
    return ESP_FAIL;
}

// ── Task ─────────────────────────────────────────────────────
void wifi_upload_task(void *pvParameters) {
    ESP_LOGI(TAG, "WiFi upload task started — Core %d",
             xPortGetCoreID());

    // Init WiFi
    esp_err_t ret = wifi_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "WiFi init failed — upload disabled");
    }

    // Init Google Sheets uploader
    google_sheets_init();

    upload_msg_t msg;

    while (1) {
        // Wait for data from processing task
        if (xQueueReceive(xUploadQueue, &msg,
                           portMAX_DELAY) != pdTRUE) {
            continue;
        }

        if (ret != ESP_OK) {
            // WiFi not available — skip upload
            ESP_LOGD(TAG, "No WiFi — skipping upload");
            continue;
        }

        // Build JSON payload
        char json_buf[512];
        json_builder_build(&msg, json_buf, sizeof(json_buf));

        // Upload to Google Sheets
        esp_err_t upload_ret = google_sheets_post(json_buf);
        if (upload_ret == ESP_OK) {
            ESP_LOGI(TAG, "Uploaded Node%d data",
                     msg.node.node_id);
        } else {
            ESP_LOGW(TAG, "Upload failed: %s",
                     esp_err_to_name(upload_ret));
        }
    }
}