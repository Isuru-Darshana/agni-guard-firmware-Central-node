#pragma once

#include "node_manager.h"
#include <stdint.h>

// Builds ACK string to send back to edge node
// Format: "A,nodeID,fireStage,seq"
void ack_builder_build(uint8_t node_id,
                       fire_stage_t stage,
                       uint16_t seq,
                       char *buf,
                       uint8_t buf_size);