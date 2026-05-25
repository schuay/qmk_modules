#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void raw_hid_send(uint8_t *data, uint8_t length);

#ifdef __cplusplus
}
#endif
