// Capture state for the QMK symbols stubbed under tests/stubs/. Tests
// reset() at SetUp() then assert on the captured vectors.

#pragma once

#include <cstdint>
#include <vector>

extern "C" {
#include "keyboard.h"
#include "report.h"
}

struct CapturedRawHid {
    std::vector<uint8_t> data;
};

struct MockQmk {
    std::vector<keyevent_t>       action_exec_calls;
    std::vector<report_mouse_t>   host_mouse_send_calls;
    std::vector<CapturedRawHid>   raw_hid_send_calls;

    // Value returned by host_last_mouse_buttons() until host_mouse_send
    // updates it. Tests set this to simulate a held button at start of frame.
    uint8_t mouse_buttons_shadow = 0;

    void reset();
};

extern MockQmk g_mock;
