// Test stub mirroring qmk_firmware/tmk_core/protocol/report.h symbols
// that native_mouse.c uses. MOUSE_BUTTON_COUNT and mouse_wheel_direction
// are owned by native_mouse.h and intentionally NOT redefined here.

#pragma once

#include <stdint.h>

typedef int16_t mouse_xy_report_t;

typedef struct {
    uint8_t           buttons;
    mouse_xy_report_t x;
    mouse_xy_report_t y;
    int8_t            v;
    int8_t            h;
    mouse_xy_report_t boot_x;
    mouse_xy_report_t boot_y;
    uint8_t           report_id;
} report_mouse_t;
