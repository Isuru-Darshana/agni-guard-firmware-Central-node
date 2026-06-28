#pragma once

#include "esp_err.h"

// Google Apps Script Web App URL
// Replace with your deployment URL
#define SHEETS_URL \
    "https://script.google.com/macros/s/AKfycbxRW5pClK6jNqA-Phbwzp9ReyEIB7n52hQF9gWsTa832-YhWANYMO7RJD0MbEu2x85_/exec"

esp_err_t google_sheets_init(void);
esp_err_t google_sheets_post(const char *json_payload);