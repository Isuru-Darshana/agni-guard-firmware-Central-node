#pragma once

#include "node_manager.h"
#include "esp_err.h"
#include <stdint.h>

// Parses CSV packet from edge node into node_data_t
// Format: "D,nodeID,T680,H680,P680,Gas,T280,H280,P280,
//          PM2.5,PM10,SOC,Voltage,seq,baseline"
esp_err_t packet_parser_parse(const char *raw,
                               uint8_t len,
                               node_data_t *out);