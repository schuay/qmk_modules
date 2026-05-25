#include "mock_qmk.h"

#include <cstring>

extern "C" {
#include "action.h"
#include "host.h"
#include "raw_hid.h"
}

MockQmk g_mock;

void MockQmk::reset() {
    action_exec_calls.clear();
    host_mouse_send_calls.clear();
    raw_hid_send_calls.clear();
    mouse_buttons_shadow = 0;
}

extern "C" {

void action_exec(keyevent_t event) {
    g_mock.action_exec_calls.push_back(event);
}

void host_mouse_send(report_mouse_t *report) {
    g_mock.host_mouse_send_calls.push_back(*report);
    g_mock.mouse_buttons_shadow = report->buttons;
}

uint8_t host_last_mouse_buttons(void) {
    return g_mock.mouse_buttons_shadow;
}

void raw_hid_send(uint8_t *data, uint8_t length) {
    CapturedRawHid c;
    c.data.assign(data, data + length);
    g_mock.raw_hid_send_calls.push_back(std::move(c));
}

} // extern "C"
