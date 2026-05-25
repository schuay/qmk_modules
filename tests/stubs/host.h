#pragma once

#include <stdint.h>

#include "report.h"

#ifdef __cplusplus
extern "C" {
#endif

void    host_mouse_send(report_mouse_t *report);
uint8_t host_last_mouse_buttons(void);

#ifdef __cplusplus
}
#endif
