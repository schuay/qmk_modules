// Copyright 2026 Jakob Linke
// SPDX-License-Identifier: GPL-2.0-or-later
//
// This file is concatenated into core's keymap_introspection.c
// translation unit BEFORE #include KEYMAP_C, via the
// community_modules_introspection.h chain-include. Nothing needs to
// be declared here at present -- the introspection helpers (in
// introspection.c) go through the lookup-or-default indirection in
// keymap_overrides.c rather than touching mouse_buttonmap /
// mouse_wheelmap directly. The header exists so the chain-include
// generation has something to grab; keep it minimal so we don't end
// up pulling unintended things into the keymap TU.

#pragma once

#include "native_mouse.h"
