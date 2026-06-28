#include "ack_builder.h"
#include "esp_log.h"
#include <stdio.h>

static const char *TAG = "ACK_BUILD";

void ack_builder_build(uint8_t node_id,
                       fire_stage_t stage,
                       uint16_t seq,
                       char *buf,
                       uint8_t buf_size) {
    snprintf(buf, buf_size, "A,%d,%d,%d",
             node_id, (int)stage, seq);

    ESP_LOGD(TAG, "ACK built: '%s'", buf);
}