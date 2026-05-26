// Copyright 2026 Jakob Linke
// SPDX-License-Identifier: GPL-2.0-or-later
//
// This file is concatenated into core's keymap_introspection.c
// translation unit BEFORE #include KEYMAP_C, via the
// community_modules_introspection.h chain-include. Declares the
// extern view of the user's mouse_buttonmap / mouse_wheelmap arrays
// so the keymap.c definitions resolve against the same prototype the
// module dispatch code (in native_mouse.c) also #includes via
// native_mouse.h.

#pragma once

#include <stdint.h>

#include "native_mouse.h"

extern const uint16_t mouse_buttonmap[][MOUSE_BUTTON_COUNT];
extern const uint16_t mouse_wheelmap[][NUM_MOUSE_WHEEL_DIRECTIONS];
