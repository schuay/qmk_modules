// Test stub mirroring qmk_firmware/quantum/keyboard.h symbols
// that native_mouse.c uses. Mouse-keypos symbols (KEYLOC_MOUSE_*,
// MOUSE_BUTTON_EVENT, MAKE_MOUSE_*_EVENT, ...) are owned by
// native_mouse.h and intentionally NOT redefined here.

#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t col;
    uint8_t row;
} keypos_t;

typedef enum keyevent_type_t {
    TICK_EVENT           = 0,
    KEY_EVENT            = 1,
    ENCODER_CW_EVENT     = 2,
    ENCODER_CCW_EVENT    = 3,
    COMBO_EVENT          = 4,
    DIP_SWITCH_ON_EVENT  = 5,
    DIP_SWITCH_OFF_EVENT = 6,
} keyevent_type_t;

typedef struct {
    keypos_t        key;
    uint16_t        time;
    keyevent_type_t type;
    bool            pressed;
} keyevent_t;

static inline uint16_t timer_read(void) {
    return 0;
}

#define MAKE_KEYPOS(row_num, col_num) ((keypos_t){.col = (col_num), .row = (row_num)})
#define MAKE_EVENT(row_num, col_num, press, event_type) ((keyevent_t){.key = MAKE_KEYPOS((row_num), (col_num)), .time = timer_read(), .type = (event_type), .pressed = (press)})
