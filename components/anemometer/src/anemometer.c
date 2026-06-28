#include "anemometer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

static const char *TAG = "ANEMOMETER";

// Pulse counter — incremented by ISR
static volatile uint32_t pulse_count = 0;

// ── ISR handler ───────────────────────────────────────────────
static void IRAM_ATTR anemometer_isr_handler(void *arg) {
    pulse_count++;
}

// ── Init ─────────────────────────────────────────────────────
esp_err_t anemometer_init(void) {
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << ANEMOMETER_PIN),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_NEGEDGE, // falling edge = pulse
    };
    gpio_config(&io_conf);

    // Install GPIO ISR service
    gpio_install_isr_service(0);
    gpio_isr_handler_add(ANEMOMETER_PIN,
                         anemometer_isr_handler, NULL);

    ESP_LOGI(TAG, "Anemometer init OK — GPIO%d "
                  "(1 pulse/s = %.1f km/h)",
             ANEMOMETER_PIN, ANEMOMETER_KMH_PER_HZ);
    return ESP_OK;
}

// ── Read ─────────────────────────────────────────────────────
// Counts pulses over ANEMOMETER_SAMPLE_MS window
// Display only — not used in fire detection algorithm
esp_err_t anemometer_read(anemometer_data_t *data) {
    // Reset counter
    pulse_count = 0;

    // Count pulses for sample window
    vTaskDelay(pdMS_TO_TICKS(ANEMOMETER_SAMPLE_MS));

    // Capture count atomically
    uint32_t count = pulse_count;

    // Convert to speed
    // pulses / sample_seconds = Hz
    // Hz * 2.4 = km/h
    float sample_s  = ANEMOMETER_SAMPLE_MS / 1000.0f;
    float hz        = (float)count / sample_s;
    data->speed_kmh = hz * ANEMOMETER_KMH_PER_HZ;
    data->speed_ms  = data->speed_kmh / 3.6f;
    data->pulse_count = count;

    ESP_LOGI(TAG, "Wind: %.1f km/h (%.2f m/s) "
                  "[%lu pulses in %dms]",
             data->speed_kmh, data->speed_ms,
             (unsigned long)count, ANEMOMETER_SAMPLE_MS);

    return ESP_OK;
}