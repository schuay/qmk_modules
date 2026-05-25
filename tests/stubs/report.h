// Test stub mirroring qmk_firmware/tmk_core/protocol/report.h symbols
// that native_mouse.c uses. Only what the module references.

#pragma once

#include <stdint.h>

#define MOUSE_BUTTON_COUNT 8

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

enum mouse_wheel_direction {
    MOUSE_WHEEL_UP    = 0,
    MOUSE_WHEEL_DOWN  = 1,
    MOUSE_WHEEL_LEFT  = 2,
    MOUSE_WHEEL_RIGHT = 3,
    NUM_MOUSE_WHEEL_DIRECTIONS,
};
