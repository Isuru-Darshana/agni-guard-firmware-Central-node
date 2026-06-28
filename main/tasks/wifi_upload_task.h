#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "processing_task.h"

void wifi_upload_task(void *pvParameters);