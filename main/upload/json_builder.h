#pragma once

#include "processing_task.h"

void json_builder_build(const upload_msg_t *msg,
                        char *buf,
                        size_t buf_size);