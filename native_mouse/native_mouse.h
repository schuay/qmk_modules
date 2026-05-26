// Copyright 2026 Jakob Linke
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "keyboard.h"  // keypos_t, keyevent_t, MAKE_EVENT, KEY_EVENT, KEYLOC_* base values
// Note: DEFAULT_MOUSE_*MAP references QK_MOUSE_* from keycodes.h. We
// don't include it here -- consumers that use the DEFAULT_* macros
// pull keycodes.h transitively via QMK_KEYBOARD_H.

/**
 * \file
 *
 * \defgroup native_mouse Native Mouse module
 * \{
 *
 * Routes host-originated mouse events that arrive over the Raw HID
 * endpoint into the QMK action pipeline, so they compose with the
 * keymap, tap-hold state, layers, and modifiers exactly like a
 * physical key.
 *
 * Companion to the `MOUSE_MAP_ENABLE` core feature: button and wheel
 * events dispatched through this module land on `mouse_buttonmap` /
 * `mouse_wheelmap`. Requires a host-side daemon (see the repo's
 * `daemon/` directory) to grab the physical mouse and forward its
 * events over Raw HID.
 *
 *
 * # Endpoint ownership
 *
 * Only one consumer can own `raw_hid_receive` at a time. This module
 * picks the right strategy based on whether VIA is in the build:
 *
 *   * `VIA_ENABLE = yes` -- the module provides a strong override of
 *     the weak `via_command_kb`, which VIA calls before its own
 *     dispatch in `raw_hid_receive`. Packets prefixed with
 *     `RAW_HID_MOUSE_PREFIX` (0xFD) are claimed; everything else falls
 *     through to VIA's normal command handling.
 *   * `VIA_ENABLE` off -- the module provides a strong override of
 *     the weak `raw_hid_receive` in `quantum/raw_hid.c`.
 *
 * A keyboard that *itself* implements `via_command_kb` will collide
 * with the module's strong override at link time. Set
 * `NATIVE_MOUSE_NO_VIA_SHIM` in that keyboard's config to suppress the
 * module's auto-hook and dispatch to `native_mouse_handle()` from
 * inside the keyboard's own `via_command_kb` (or `raw_hid_receive`).
 *
 *
 * # Wire protocol
 *
 * All packets are exactly `RAW_EPSIZE` (32 bytes); unused bytes are
 * zero. Multi-byte integers are little-endian.
 *
 *     [0xFD] [subkind] [payload (30 bytes)]
 *
 * Single-prefix-byte design lets one consumer claim the dispatch on
 * one top-level byte (analogous to Vial's `0xFE` pattern) instead of
 * carving a range out of the global namespace.
 *
 *
 * # Subkinds
 *
 *     0x00  GET_VERSION    -- no body. Reply: VERSION_REPLY.
 *     0x01  PING           -- u8[30] echo payload. Reply: PONG.
 *     0x10  FRAME          -- composite event for one evdev frame:
 *                              int16 LE rel_x
 *                              int16 LE rel_y
 *                              int8  wheel_vert
 *                              int8  wheel_horiz
 *                              uint8 buttons_pressed_mask
 *                              uint8 buttons_released_mask
 *                              (8 bytes; remainder reserved-zero)
 *     0x80  VERSION_REPLY  -- u8 major, u8 minor, u8[28] capabilities bitmap.
 *     0x81  PONG           -- u8[30] echoed from PING payload.
 *
 * Subkind ranges are loosely organised: 0x00..0x0F meta (host->kbd),
 * 0x10..0x7F events (host->kbd), 0x80..0xFF replies (kbd->host, by
 * convention `request | 0x80`).
 *
 * FRAME is the only event subkind; one packet per evdev frame keeps
 * USB transactions low and gives the firmware atomic visibility into
 * the user's intent for that frame. Handler dispatch order within a
 * FRAME packet: presses first (so HRM settling via HOLD_ON_OTHER_KEY_PRESS
 * / CHORDAL_HOLD happens before motion or wheel), then motion, then
 * wheel, then releases.
 *
 *
 * # Forward-compat rules
 *
 * - Unknown prefix: silent no-op (the auto-hook only consumes 0xFD).
 * - Unknown subkind: silent no-op (we own the prefix but skip what we
 *   don't know).
 * - Short message (length below the subkind's documented minimum):
 *   silent no-op.
 * - Subkinds are append-only; meaning of a shipped subkind never changes.
 * - `major` is pinned at 1 forever; only-additive changes.
 * - The `VERSION_REPLY` capabilities bitmap lets a newer daemon detect
 *   which subkinds an older firmware decodes, so it can degrade
 *   gracefully without forcing a re-flash.
 *
 *
 * # Endpoint ordering
 *
 * The "modifier-before-click" ordering that motivates this module
 * relies on keyboard and mouse reports landing in a single FIFO into
 * one USB IN endpoint. Both `KEYBOARD_SHARED_EP` and `MOUSE_SHARED_EP`
 * must be defined; the build hard-errors below if either is missing.
 * With distinct endpoints, xHCI URB completion order is
 * implementation-defined and the cross-device race reappears one layer
 * lower than libinput.
 *
 * The shared endpoint queue holds `SHARED_IN_CAPACITY` reports
 * (default 4). A burst of more than that many reports queued faster
 * than the host polls (`bInterval` ms) can block `obqWriteTimeout`
 * for up to 100 ms.
 *
 *
 * # Drop-message recovery
 *
 * USB Raw HID is best-effort. Lost packets are accepted as a failure
 * mode: the protocol carries stateless events only (no per-event ack,
 * no firmware-side retransmit). In practice USB drops are vanishingly
 * rare. The host-side daemon is the right place for any retry or
 * watchdog policy if a use case ever needs one.
 *
 *
 * # Transport scope
 *
 * Firmware side is transport-agnostic: uses `raw_hid_send` /
 * `raw_hid_receive`, which dispatch through `host_driver_t.send_raw_hid`
 * and work over USB or Bluetooth. The reference host daemon targets
 * Linux hidraw only; daemons for other transports / OSes would share
 * the wire protocol spec but are out of scope here.
 */

#if !defined(KEYBOARD_SHARED_EP) || !defined(MOUSE_SHARED_EP)
#    error "native_mouse requires KEYBOARD_SHARED_EP and MOUSE_SHARED_EP so keyboard and mouse reports share a single USB IN endpoint FIFO. See the 'Endpoint ordering' section in native_mouse.h."
#endif

/* ------------------------------------------------------------------
 * Mouse-map ABI surface
 *
 * This module owns every symbol related to the "mouse keypos" world:
 * the keyevent_t.type values, the keypos_t.row sentinels, the per-axis
 * count constants, the event-factory macros, and the layered keymap
 * arrays (mouse_buttonmap / mouse_wheelmap). Core knows nothing about
 * any of it.
 *
 * Value reservations:
 *   - keyevent_type_t: 7 (button), 8 (wheel) -- next free after the
 *     core-reserved labels in quantum/keyboard.h. Assigning a uint8 to
 *     keyevent_t.type is implicit-int-to-enum in C, which the action
 *     pipeline accepts (CHORDAL_HOLD only checks != KEY_EVENT).
 *   - KEYLOC_*:        248 (wheel), 249 (button) -- in the
 *     core-reserved range, below KEYLOC_DIP_SWITCH_OFF=250.
 * ------------------------------------------------------------------ */

/* Mouse-button slot count. Width of the mouse_buttonmap row dimension
 * and of the buttons mask in QMK's HID mouse descriptor. Hard-pinned
 * at 8 because the descriptor in tmk_core/protocol/usb_descriptor.c
 * uses a literal 8-bit buttons field; raising this would be a
 * descriptor change out of scope here. */
#define MOUSE_BUTTON_COUNT 8

/* Mouse wheel directions. The col index of MOUSE_WHEEL_EVENTs and the
 * second dimension of mouse_wheelmap. */
enum mouse_wheel_direction {
    MOUSE_WHEEL_UP    = 0,
    MOUSE_WHEEL_DOWN  = 1,
    MOUSE_WHEEL_LEFT  = 2,
    MOUSE_WHEEL_RIGHT = 3,
    NUM_MOUSE_WHEEL_DIRECTIONS,
};

/* keypos_t.row sentinels for mouse-keypos events. Picked below
 * KEYLOC_DIP_SWITCH_OFF (250) so future core additions can grow down
 * without clashing. Values are intentionally outside MATRIX_ROWS. */
#define KEYLOC_MOUSE_BUTTON 249
#define KEYLOC_MOUSE_WHEEL 248

/* keyevent_t.type values for mouse-keypos events. Reservation extends
 * the core-defined keyevent_type_t enum. The explicit cast is what
 * makes assigning these to .type work in both C and C++ (C++ rejects
 * raw int -> enum conversion). */
#define MOUSE_BUTTON_EVENT ((keyevent_type_t)7)
#define MOUSE_WHEEL_EVENT ((keyevent_type_t)8)

static inline bool IS_MOUSE_BUTTON_EVENT(const keyevent_t event) {
    return event.type == MOUSE_BUTTON_EVENT;
}
static inline bool IS_MOUSE_WHEEL_EVENT(const keyevent_t event) {
    return event.type == MOUSE_WHEEL_EVENT;
}
static inline bool IS_MOUSEEVENT(const keyevent_t event) {
    return IS_MOUSE_BUTTON_EVENT(event) || IS_MOUSE_WHEEL_EVENT(event);
}

/* Mouse events.
 *
 * Synthesize a keyevent that flows through QMK's normal action pipeline
 * (action_exec -> process_record_quantum -> keymap_key_to_keycode).
 * Hosts of external mouse activity -- a Raw HID dispatcher, a
 * pointing-device button handler, a foot-pedal sensor -- call these
 * to inject button/wheel events into the keymap-level dispatch via
 * mouse_buttonmap / mouse_wheelmap.
 *
 *   btn_id: 0..7, indexing the eight buttons QMK's mouse HID descriptor
 *           already exposes (Button 1..Button 8, matching the kernel
 *           evdev codes BTN_LEFT, BTN_RIGHT, BTN_MIDDLE, BTN_SIDE,
 *           BTN_EXTRA, BTN_FORWARD, BTN_BACK, BTN_TASK).
 *   dir:    one of MOUSE_WHEEL_UP, MOUSE_WHEEL_DOWN, MOUSE_WHEEL_LEFT,
 *           MOUSE_WHEEL_RIGHT (0..3).
 */
#define MAKE_MOUSE_BUTTON_EVENT(btn_id, press) MAKE_EVENT(KEYLOC_MOUSE_BUTTON, (btn_id), (press), MOUSE_BUTTON_EVENT)
#define MAKE_MOUSE_WHEEL_EVENT(dir, press) MAKE_EVENT(KEYLOC_MOUSE_WHEEL, (dir), (press), MOUSE_WHEEL_EVENT)

/* Identity-passthrough initializer lists for one row of mouse_buttonmap
 * or mouse_wheelmap. Use these to give a layer "act like a normal mouse"
 * behavior without spelling out every keycode:
 *
 *     const uint16_t PROGMEM mouse_buttonmap[][MOUSE_BUTTON_COUNT] = {
 *         [BASE]    = DEFAULT_MOUSE_BUTTONMAP,
 *         [GAMING]  = {KC_Q, KC_W, ...},
 *         [BROWSER] = DEFAULT_MOUSE_BUTTONMAP,
 *     };
 */
#define DEFAULT_MOUSE_BUTTONMAP {QK_MOUSE_BUTTON_1, QK_MOUSE_BUTTON_2, QK_MOUSE_BUTTON_3, QK_MOUSE_BUTTON_4, QK_MOUSE_BUTTON_5, QK_MOUSE_BUTTON_6, QK_MOUSE_BUTTON_7, QK_MOUSE_BUTTON_8}
#define DEFAULT_MOUSE_WHEELMAP {QK_MOUSE_WHEEL_UP, QK_MOUSE_WHEEL_DOWN, QK_MOUSE_WHEEL_LEFT, QK_MOUSE_WHEEL_RIGHT}

/* Introspection helpers, defined in introspection.c (compiled inside
 * core's keymap_introspection.c translation unit). */
uint8_t  mouse_buttonmap_layer_count_raw(void);
uint8_t  mouse_buttonmap_layer_count(void);
uint16_t keycode_at_mouse_buttonmap_location_raw(uint8_t layer_num, uint8_t button_idx);
uint16_t keycode_at_mouse_buttonmap_location(uint8_t layer_num, uint8_t button_idx);
uint8_t  mouse_wheelmap_layer_count_raw(void);
uint8_t  mouse_wheelmap_layer_count(void);
uint16_t keycode_at_mouse_wheelmap_location_raw(uint8_t layer_num, uint8_t direction);
uint16_t keycode_at_mouse_wheelmap_location(uint8_t layer_num, uint8_t direction);

/* ------------------------------------------------------------------
 * Raw HID transport
 * ------------------------------------------------------------------ */

#ifndef RAW_HID_MOUSE_PREFIX
#    define RAW_HID_MOUSE_PREFIX 0xFD
#endif

#define RAW_HID_MOUSE_PROTOCOL_MAJOR 1
#define RAW_HID_MOUSE_PROTOCOL_MINOR 0

/* Subkind constants. See protocol spec above. */
enum raw_hid_mouse_subkind {
    RAW_HID_MOUSE_SUB_GET_VERSION   = 0x00,
    RAW_HID_MOUSE_SUB_PING          = 0x01,
    RAW_HID_MOUSE_SUB_FRAME         = 0x10,
    RAW_HID_MOUSE_SUB_VERSION_REPLY = 0x80,
    RAW_HID_MOUSE_SUB_PONG          = 0x81,
};

/**
 * \brief Decode and dispatch one Raw HID packet owned by this module.
 *
 * The caller is responsible for verifying the prefix byte
 * (`data[0] == RAW_HID_MOUSE_PREFIX`) -- the module's auto-hook does
 * this. Exposed for keyboards that opt out of the auto-hook with
 * `NATIVE_MOUSE_NO_VIA_SHIM` and dispatch to this function from their
 * own `via_command_kb` or `raw_hid_receive`.
 *
 * Short / malformed packets are silent no-ops.
 */
void native_mouse_handle(uint8_t *data, uint8_t length);

/** \} */
