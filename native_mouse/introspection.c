// Copyright 2026 Jakob Linke
// SPDX-License-Identifier: GPL-2.0-or-later
//
// This file is concatenated into core's keymap_introspection.c
// translation unit AFTER #include KEYMAP_C, via the
// community_modules_introspection.c chain-include. The user's
// mouse_buttonmap / mouse_wheelmap (if defined) are now in scope, and
// NUM_KEYMAP_LAYERS_RAW is already defined as a macro earlier in
// keymap_introspection.c.
//
// Lookups go through mouse_buttonmap_lookup_or_default() /
// mouse_wheelmap_lookup_or_default() in keymap_overrides.c rather than
// indexing the keymap arrays directly. That helper does the runtime
// null-check against a weak extern of mouse_buttonmap/mouse_wheelmap,
// so the user can omit the arrays entirely and get the identity
// passthrough defined in keymap_overrides.c.

#include "keycode.h"

// Defined in keymap_overrides.c (which intentionally does not see
// KEYMAP_C, so the weak null-check stays meaningful under all GCC and
// LTO settings).
uint16_t mouse_buttonmap_lookup_or_default(uint8_t layer_num, uint8_t button_idx);
uint16_t mouse_wheelmap_lookup_or_default(uint8_t layer_num, uint8_t direction);

// Mouse maps are sized to match the keymap layer count by contract.
// There is no separate dimension on the mouse_buttonmap / mouse_wheelmap
// side -- the user supplies one row per keymap layer (or omits the map
// entirely, in which case the default-passthrough table in
// keymap_overrides.c serves up to MAX_LAYER layers' worth of identity
// rows).

uint8_t mouse_buttonmap_layer_count_raw(void) {
    return NUM_KEYMAP_LAYERS_RAW;
}

__attribute__((weak)) uint8_t mouse_buttonmap_layer_count(void) {
    return mouse_buttonmap_layer_count_raw();
}

uint16_t keycode_at_mouse_buttonmap_location_raw(uint8_t layer_num, uint8_t button_idx) {
    if (layer_num >= NUM_KEYMAP_LAYERS_RAW || button_idx >= MOUSE_BUTTON_COUNT) {
        return KC_TRNS;
    }
    return mouse_buttonmap_lookup_or_default(layer_num, button_idx);
}

__attribute__((weak)) uint16_t keycode_at_mouse_buttonmap_location(uint8_t layer_num, uint8_t button_idx) {
    return keycode_at_mouse_buttonmap_location_raw(layer_num, button_idx);
}

uint8_t mouse_wheelmap_layer_count_raw(void) {
    return NUM_KEYMAP_LAYERS_RAW;
}

__attribute__((weak)) uint8_t mouse_wheelmap_layer_count(void) {
    return mouse_wheelmap_layer_count_raw();
}

uint16_t keycode_at_mouse_wheelmap_location_raw(uint8_t layer_num, uint8_t direction) {
    if (layer_num >= NUM_KEYMAP_LAYERS_RAW || direction >= NUM_MOUSE_WHEEL_DIRECTIONS) {
        return KC_TRNS;
    }
    return mouse_wheelmap_lookup_or_default(layer_num, direction);
}

__attribute__((weak)) uint16_t keycode_at_mouse_wheelmap_location(uint8_t layer_num, uint8_t direction) {
    return keycode_at_mouse_wheelmap_location_raw(layer_num, direction);
}
