// Copyright 2026 Jakob Linke
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Strong overrides of the core dispatch functions that core needs to
// know nothing about under the strict-bar upstream. Lives in a
// dedicated translation unit so the standalone tests/ harness (which
// only exercises the Raw HID protocol decoder in native_mouse.c) does
// not need stubs for the wider QMK action-pipeline surface.

#include "native_mouse.h"

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>

#include "action_layer.h"
#include "keycode.h"
#include "keymap_introspection.h"

#ifdef ENCODER_MAP_ENABLE
#    include "encoder.h"
#endif
#ifdef DIP_SWITCH_MAP_ENABLE
#    include "dip_switch.h"
#endif

// ---------------------------------------------------------------------
// keymap_key_to_keycode override
//
// Bound to core's weak `uint16_t keymap_key_to_keycode(...)` in
// quantum/keymap_common.c. The default body lives in core; we replace
// it. Matrix / encoder / dip-switch helpers are all declared in
// quantum/keymap_introspection.h, so this override is robust against
// internal core refactors as long as those four helper functions stay
// stable.
//
// Brittleness contract: if core ever adds a new KEYLOC_* sentinel
// and a new dispatch helper, this override will silently miss the new
// sentinel until the module is updated to forward to it. Worth a
// scheduled re-check on every QMK release.
// ---------------------------------------------------------------------

uint16_t keymap_key_to_keycode(uint8_t layer, keypos_t key) {
    if (key.row < MATRIX_ROWS && key.col < MATRIX_COLS) {
        return keycode_at_keymap_location(layer, key.row, key.col);
    }
#ifdef ENCODER_MAP_ENABLE
    if (key.row == KEYLOC_ENCODER_CW && key.col < NUM_ENCODERS) {
        return keycode_at_encodermap_location(layer, key.col, true);
    }
    if (key.row == KEYLOC_ENCODER_CCW && key.col < NUM_ENCODERS) {
        return keycode_at_encodermap_location(layer, key.col, false);
    }
#endif
#ifdef DIP_SWITCH_MAP_ENABLE
    if (key.row == KEYLOC_DIP_SWITCH_ON && key.col < NUM_DIP_SWITCHES) {
        return keycode_at_dip_switch_map_location(key.col, true);
    }
    if (key.row == KEYLOC_DIP_SWITCH_OFF && key.col < NUM_DIP_SWITCHES) {
        return keycode_at_dip_switch_map_location(key.col, false);
    }
#endif
    if (key.row == KEYLOC_MOUSE_BUTTON && key.col < MOUSE_BUTTON_COUNT) {
        return keycode_at_mouse_buttonmap_location(layer, key.col);
    }
    if (key.row == KEYLOC_MOUSE_WHEEL && key.col < NUM_MOUSE_WHEEL_DIRECTIONS) {
        return keycode_at_mouse_wheelmap_location(layer, key.col);
    }
    return KC_NO;
}

// ---------------------------------------------------------------------
// source-layer cache overrides
//
// Core exposes weak update_source_layers_cache / read_source_layers_cache
// wrappers around *_default. We strong-override the wrappers, add per-
// axis caches for the mouse-keypos rows, and delegate everything else
// to the defaults.
//
// Core's update/read_source_layers_cache_impl are file-scope private
// in action_layer.c, so we replicate the (6-line) bodies here. The
// algorithm is stable; if core ever changes the bit-packing the module
// will need to be re-synced.
// ---------------------------------------------------------------------

#if !defined(NO_ACTION_LAYER) && !defined(STRICT_LAYER_RELEASE)

static uint8_t mouse_button_source_layers_cache[(MOUSE_BUTTON_COUNT + CHAR_BIT - 1) / CHAR_BIT][MAX_LAYER_BITS]        = {{0}};
static uint8_t mouse_wheel_source_layers_cache[(NUM_MOUSE_WHEEL_DIRECTIONS + CHAR_BIT - 1) / CHAR_BIT][MAX_LAYER_BITS] = {{0}};

static void native_mouse_update_cache_impl(uint8_t layer, uint16_t entry_number, uint8_t cache[][MAX_LAYER_BITS]) {
    const uint16_t storage_idx = entry_number / CHAR_BIT;
    const uint8_t  storage_bit = entry_number % CHAR_BIT;
    for (uint8_t bit_number = 0; bit_number < MAX_LAYER_BITS; bit_number++) {
        cache[storage_idx][bit_number] ^= (-((layer & (1U << bit_number)) != 0) ^ cache[storage_idx][bit_number]) & (1U << storage_bit);
    }
}

static uint8_t native_mouse_read_cache_impl(uint16_t entry_number, uint8_t cache[][MAX_LAYER_BITS]) {
    const uint16_t storage_idx = entry_number / CHAR_BIT;
    const uint8_t  storage_bit = entry_number % CHAR_BIT;
    uint8_t        layer       = 0;
    for (uint8_t bit_number = 0; bit_number < MAX_LAYER_BITS; bit_number++) {
        layer |= ((cache[storage_idx][bit_number] & (1U << storage_bit)) != 0) << bit_number;
    }
    return layer;
}

void update_source_layers_cache(keypos_t key, uint8_t layer) {
    if (key.row == KEYLOC_MOUSE_BUTTON && key.col < MOUSE_BUTTON_COUNT) {
        native_mouse_update_cache_impl(layer, key.col, mouse_button_source_layers_cache);
        return;
    }
    if (key.row == KEYLOC_MOUSE_WHEEL && key.col < NUM_MOUSE_WHEEL_DIRECTIONS) {
        native_mouse_update_cache_impl(layer, key.col, mouse_wheel_source_layers_cache);
        return;
    }
    update_source_layers_cache_default(key, layer);
}

uint8_t read_source_layers_cache(keypos_t key) {
    if (key.row == KEYLOC_MOUSE_BUTTON && key.col < MOUSE_BUTTON_COUNT) {
        return native_mouse_read_cache_impl(key.col, mouse_button_source_layers_cache);
    }
    if (key.row == KEYLOC_MOUSE_WHEEL && key.col < NUM_MOUSE_WHEEL_DIRECTIONS) {
        return native_mouse_read_cache_impl(key.col, mouse_wheel_source_layers_cache);
    }
    return read_source_layers_cache_default(key);
}

#endif // !NO_ACTION_LAYER && !STRICT_LAYER_RELEASE
