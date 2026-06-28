#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "node_manager.h"
#include "lora_rx_task.h"

void lora_tx_task(void *pvParameters);