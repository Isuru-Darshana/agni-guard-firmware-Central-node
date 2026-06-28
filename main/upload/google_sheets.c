#include "google_sheets.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "GSHEETS";

esp_err_t google_sheets_init(void) {
    ESP_LOGI(TAG, "Google Sheets uploader ready");
    ESP_LOGI(TAG, "URL: %s", SHEETS_URL);
    return ESP_OK;
}

esp_err_t google_sheets_post(const char *json_payload) {
    esp_http_client_config_t config = {
        .url              = SHEETS_URL,
        .method           = HTTP_METHOD_POST,
        .timeout_ms       = 10000,
        .skip_cert_common_name_check = true,
    };

    esp_http_client_handle_t client =
        esp_http_client_init(&config);

    esp_http_client_set_header(client,
        "Content-Type", "application/json");
    esp_http_client_set_post_field(client,
        json_payload, strlen(json_payload));

    esp_err_t ret = esp_http_client_perform(client);

    if (ret == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "HTTP POST status=%d", status);
        if (status != 200 && status != 302) {
            ret = ESP_FAIL;
        }
    } else {
        ESP_LOGE(TAG, "HTTP POST failed: %s",
                 esp_err_to_name(ret));
    }

    esp_http_client_cleanup(client);
    return ret;
}