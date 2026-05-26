// Copyright 2026 Jakob Linke
// SPDX-License-Identifier: GPL-2.0-or-later
//
// This file is concatenated into core's keymap_introspection.c
// translation unit AFTER #include KEYMAP_C, via the
// community_modules_introspection.c chain-include. mouse_buttonmap /
// mouse_wheelmap are now in scope from the user's keymap.c, and
// NUM_KEYMAP_LAYERS_RAW is already defined as a macro earlier in
// keymap_introspection.c.

#include "compiler_support.h"
#include "keycode.h"

#define NUM_MOUSE_BUTTONMAP_LAYERS_RAW ((uint8_t)(sizeof(mouse_buttonmap) / ((MOUSE_BUTTON_COUNT) * sizeof(uint16_t))))
#define NUM_MOUSE_WHEELMAP_LAYERS_RAW ((uint8_t)(sizeof(mouse_wheelmap) / ((NUM_MOUSE_WHEEL_DIRECTIONS) * sizeof(uint16_t))))

STATIC_ASSERT(NUM_KEYMAP_LAYERS_RAW == NUM_MOUSE_BUTTONMAP_LAYERS_RAW, "Number of mouse_buttonmap layers doesn't match the number of keymap layers");
STATIC_ASSERT(NUM_KEYMAP_LAYERS_RAW == NUM_MOUSE_WHEELMAP_LAYERS_RAW, "Number of mouse_wheelmap layers doesn't match the number of keymap layers");

uint8_t mouse_buttonmap_layer_count_raw(void) {
    return NUM_MOUSE_BUTTONMAP_LAYERS_RAW;
}

__attribute__((weak)) uint8_t mouse_buttonmap_layer_count(void) {
    return mouse_buttonmap_layer_count_raw();
}

uint16_t keycode_at_mouse_buttonmap_location_raw(uint8_t layer_num, uint8_t button_idx) {
    if (layer_num < NUM_MOUSE_BUTTONMAP_LAYERS_RAW && button_idx < MOUSE_BUTTON_COUNT) {
        return pgm_read_word(&mouse_buttonmap[layer_num][button_idx]);
    }
    return KC_TRNS;
}

__attribute__((weak)) uint16_t keycode_at_mouse_buttonmap_location(uint8_t layer_num, uint8_t button_idx) {
    return keycode_at_mouse_buttonmap_location_raw(layer_num, button_idx);
}

uint8_t mouse_wheelmap_layer_count_raw(void) {
    return NUM_MOUSE_WHEELMAP_LAYERS_RAW;
}

__attribute__((weak)) uint8_t mouse_wheelmap_layer_count(void) {
    return mouse_wheelmap_layer_count_raw();
}

uint16_t keycode_at_mouse_wheelmap_location_raw(uint8_t layer_num, uint8_t direction) {
    if (layer_num < NUM_MOUSE_WHEELMAP_LAYERS_RAW && direction < NUM_MOUSE_WHEEL_DIRECTIONS) {
        return pgm_read_word(&mouse_wheelmap[layer_num][direction]);
    }
    return KC_TRNS;
}

__attribute__((weak)) uint16_t keycode_at_mouse_wheelmap_location(uint8_t layer_num, uint8_t direction) {
    return keycode_at_mouse_wheelmap_location_raw(layer_num, direction);
}
