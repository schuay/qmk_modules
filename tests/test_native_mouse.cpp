#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <cstring>

#include "mock_qmk.h"

extern "C" {
#include "native_mouse.h"

// Provided by native_mouse.c when neither VIA_ENABLE nor
// NATIVE_MOUSE_NO_VIA_SHIM is defined (the no-VIA build claims
// raw_hid_receive directly). Declared here so tests can drive the
// prefix-check path without going through QMK's runtime.
void raw_hid_receive(uint8_t *data, uint8_t length);
}

namespace {

constexpr uint8_t kFrameSize = 32;
constexpr uint8_t kPrefix    = 0xFD;
constexpr uint8_t kSubGetVer = 0x00;
constexpr uint8_t kSubPing   = 0x01;
constexpr uint8_t kSubFrame  = 0x10;
constexpr uint8_t kSubVerReply = 0x80;
constexpr uint8_t kSubPong     = 0x81;

// Build a full 32-byte FRAME packet with optional fields.
std::array<uint8_t, kFrameSize> make_frame(int16_t dx = 0, int16_t dy = 0, int8_t wv = 0, int8_t wh = 0, uint8_t press_mask = 0, uint8_t release_mask = 0) {
    std::array<uint8_t, kFrameSize> f{};
    f[0] = kPrefix;
    f[1] = kSubFrame;
    f[2] = static_cast<uint8_t>(dx & 0xFF);
    f[3] = static_cast<uint8_t>((dx >> 8) & 0xFF);
    f[4] = static_cast<uint8_t>(dy & 0xFF);
    f[5] = static_cast<uint8_t>((dy >> 8) & 0xFF);
    f[6] = static_cast<uint8_t>(wv);
    f[7] = static_cast<uint8_t>(wh);
    f[8] = press_mask;
    f[9] = release_mask;
    return f;
}

void send(std::array<uint8_t, kFrameSize> &pkt) {
    raw_hid_receive(pkt.data(), kFrameSize);
}

// keyevent_t equality for assertions. Ignore `.time`: it comes from
// timer_read() which the stub returns 0, but pinning it would just be
// reasserting the stub.
testing::AssertionResult IsKeyEvent(const keyevent_t &got, uint8_t row, uint8_t col, keyevent_type_t type, bool pressed) {
    if (got.key.row != row || got.key.col != col || got.type != type || got.pressed != pressed) {
        return testing::AssertionFailure() << "expected {row=" << int(row) << ", col=" << int(col) << ", type=" << int(type) << ", pressed=" << pressed << "}, "
                                           << "got {row=" << int(got.key.row) << ", col=" << int(got.key.col) << ", type=" << int(got.type) << ", pressed=" << got.pressed << "}";
    }
    return testing::AssertionSuccess();
}

} // namespace

class NativeMouse : public ::testing::Test {
   protected:
    void SetUp() override {
        g_mock.reset();
    }
};

// --- Prefix / length gates ----------------------------------------------

TEST_F(NativeMouse, foreign_prefix_is_ignored) {
    std::array<uint8_t, kFrameSize> pkt{};
    pkt[0] = 0xFE; // not RAW_HID_MOUSE_PREFIX
    pkt[1] = kSubFrame;
    send(pkt);
    EXPECT_TRUE(g_mock.action_exec_calls.empty());
    EXPECT_TRUE(g_mock.host_mouse_send_calls.empty());
    EXPECT_TRUE(g_mock.raw_hid_send_calls.empty());
}

TEST_F(NativeMouse, zero_length_packet_is_ignored) {
    uint8_t dummy = 0;
    raw_hid_receive(&dummy, 0);
    EXPECT_TRUE(g_mock.action_exec_calls.empty());
    EXPECT_TRUE(g_mock.host_mouse_send_calls.empty());
    EXPECT_TRUE(g_mock.raw_hid_send_calls.empty());
}

TEST_F(NativeMouse, prefix_only_packet_is_ignored) {
    uint8_t pkt[1] = {kPrefix};
    raw_hid_receive(pkt, sizeof(pkt));
    EXPECT_TRUE(g_mock.action_exec_calls.empty());
    EXPECT_TRUE(g_mock.host_mouse_send_calls.empty());
    EXPECT_TRUE(g_mock.raw_hid_send_calls.empty());
}

TEST_F(NativeMouse, unknown_subkind_silently_consumed) {
    std::array<uint8_t, kFrameSize> pkt{};
    pkt[0] = kPrefix;
    pkt[1] = 0x99; // not a defined subkind
    send(pkt);
    EXPECT_TRUE(g_mock.action_exec_calls.empty());
    EXPECT_TRUE(g_mock.host_mouse_send_calls.empty());
    EXPECT_TRUE(g_mock.raw_hid_send_calls.empty());
}

TEST_F(NativeMouse, frame_with_short_body_silently_consumed) {
    // length 5 -> body_len 3, below the 8-byte minimum.
    uint8_t pkt[5] = {kPrefix, kSubFrame, 0x01, 0x02, 0x03};
    raw_hid_receive(pkt, sizeof(pkt));
    EXPECT_TRUE(g_mock.action_exec_calls.empty());
    EXPECT_TRUE(g_mock.host_mouse_send_calls.empty());
    EXPECT_TRUE(g_mock.raw_hid_send_calls.empty());
}

// --- Motion -------------------------------------------------------------

TEST_F(NativeMouse, motion_only_emits_one_mouse_report) {
    auto pkt = make_frame(/*dx=*/10, /*dy=*/-5);
    send(pkt);
    ASSERT_EQ(g_mock.host_mouse_send_calls.size(), 1u);
    EXPECT_EQ(g_mock.host_mouse_send_calls[0].x, 10);
    EXPECT_EQ(g_mock.host_mouse_send_calls[0].y, -5);
    EXPECT_EQ(g_mock.host_mouse_send_calls[0].buttons, 0u);
    EXPECT_TRUE(g_mock.action_exec_calls.empty());
}

TEST_F(NativeMouse, motion_only_preserves_held_buttons_for_drag) {
    // Simulate button 0 already held on the wire.
    g_mock.mouse_buttons_shadow = 0x01;
    auto pkt = make_frame(/*dx=*/7, /*dy=*/0);
    send(pkt);
    ASSERT_EQ(g_mock.host_mouse_send_calls.size(), 1u);
    EXPECT_EQ(g_mock.host_mouse_send_calls[0].buttons, 0x01);
    EXPECT_EQ(g_mock.host_mouse_send_calls[0].x, 7);
}

TEST_F(NativeMouse, zero_motion_emits_no_report) {
    auto pkt = make_frame(/*dx=*/0, /*dy=*/0); // and no buttons / wheel
    send(pkt);
    EXPECT_TRUE(g_mock.host_mouse_send_calls.empty());
    EXPECT_TRUE(g_mock.action_exec_calls.empty());
}

// --- Buttons ------------------------------------------------------------

TEST_F(NativeMouse, single_button_press_dispatches_one_action_exec) {
    auto pkt = make_frame(0, 0, 0, 0, /*press=*/(1u << 2));
    send(pkt);
    ASSERT_EQ(g_mock.action_exec_calls.size(), 1u);
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[0], KEYLOC_MOUSE_BUTTON, 2, MOUSE_BUTTON_EVENT, true));
    EXPECT_TRUE(g_mock.host_mouse_send_calls.empty());
}

TEST_F(NativeMouse, single_button_release_dispatches_one_action_exec) {
    auto pkt = make_frame(0, 0, 0, 0, 0, /*release=*/(1u << 3));
    send(pkt);
    ASSERT_EQ(g_mock.action_exec_calls.size(), 1u);
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[0], KEYLOC_MOUSE_BUTTON, 3, MOUSE_BUTTON_EVENT, false));
}

TEST_F(NativeMouse, multiple_buttons_in_one_mask_dispatched_each) {
    auto pkt = make_frame(0, 0, 0, 0, /*press=*/(1u << 0) | (1u << 2) | (1u << 7));
    send(pkt);
    ASSERT_EQ(g_mock.action_exec_calls.size(), 3u);
    // Dispatched in ascending button order per the for-loop in handle_frame.
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[0], KEYLOC_MOUSE_BUTTON, 0, MOUSE_BUTTON_EVENT, true));
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[1], KEYLOC_MOUSE_BUTTON, 2, MOUSE_BUTTON_EVENT, true));
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[2], KEYLOC_MOUSE_BUTTON, 7, MOUSE_BUTTON_EVENT, true));
}

// --- Wheel --------------------------------------------------------------

TEST_F(NativeMouse, wheel_up_one_tick_dispatches_press_and_release) {
    auto pkt = make_frame(0, 0, /*wv=*/1);
    send(pkt);
    ASSERT_EQ(g_mock.action_exec_calls.size(), 2u);
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[0], KEYLOC_MOUSE_WHEEL, MOUSE_WHEEL_UP, MOUSE_WHEEL_EVENT, true));
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[1], KEYLOC_MOUSE_WHEEL, MOUSE_WHEEL_UP, MOUSE_WHEEL_EVENT, false));
}

TEST_F(NativeMouse, wheel_down_negative_delta_inverts_direction) {
    auto pkt = make_frame(0, 0, /*wv=*/-1);
    send(pkt);
    ASSERT_EQ(g_mock.action_exec_calls.size(), 2u);
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[0], KEYLOC_MOUSE_WHEEL, MOUSE_WHEEL_DOWN, MOUSE_WHEEL_EVENT, true));
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[1], KEYLOC_MOUSE_WHEEL, MOUSE_WHEEL_DOWN, MOUSE_WHEEL_EVENT, false));
}

TEST_F(NativeMouse, wheel_horizontal_right_then_left) {
    {
        auto pkt = make_frame(0, 0, 0, /*wh=*/1);
        send(pkt);
        ASSERT_EQ(g_mock.action_exec_calls.size(), 2u);
        EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[0], KEYLOC_MOUSE_WHEEL, MOUSE_WHEEL_RIGHT, MOUSE_WHEEL_EVENT, true));
    }
    g_mock.reset();
    {
        auto pkt = make_frame(0, 0, 0, /*wh=*/-1);
        send(pkt);
        ASSERT_EQ(g_mock.action_exec_calls.size(), 2u);
        EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[0], KEYLOC_MOUSE_WHEEL, MOUSE_WHEEL_LEFT, MOUSE_WHEEL_EVENT, true));
    }
}

TEST_F(NativeMouse, wheel_tick_count_clamped_to_max_per_frame) {
    // Module's RAW_HID_MOUSE_MAX_WHEEL_TICKS_PER_FRAME default is 8.
    // A delta of 100 must produce exactly 8 press+release pairs = 16 events.
    auto pkt = make_frame(0, 0, /*wv=*/100);
    send(pkt);
    EXPECT_EQ(g_mock.action_exec_calls.size(), 16u);
}

TEST_F(NativeMouse, wheel_int8_min_negative_clamps_without_overflow) {
    // INT8_MIN = -128; negation in int8 would overflow. The module
    // promotes through int before negating, so this must not invoke UB
    // and the clamp still produces exactly MAX events.
    auto pkt = make_frame(0, 0, /*wv=*/-128);
    send(pkt);
    EXPECT_EQ(g_mock.action_exec_calls.size(), 16u);
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[0], KEYLOC_MOUSE_WHEEL, MOUSE_WHEEL_DOWN, MOUSE_WHEEL_EVENT, true));
}

// --- Dispatch ordering --------------------------------------------------

TEST_F(NativeMouse, dispatch_order_is_press_motion_wheel_release) {
    auto pkt = make_frame(/*dx=*/3, /*dy=*/0, /*wv=*/1, /*wh=*/0, /*press=*/(1u << 0), /*release=*/(1u << 1));
    send(pkt);

    // Expected sequence:
    //   action_exec(button 0 press)
    //   host_mouse_send(motion)
    //   action_exec(wheel up press)
    //   action_exec(wheel up release)
    //   action_exec(button 1 release)
    ASSERT_EQ(g_mock.action_exec_calls.size(), 4u);
    ASSERT_EQ(g_mock.host_mouse_send_calls.size(), 1u);

    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[0], KEYLOC_MOUSE_BUTTON, 0, MOUSE_BUTTON_EVENT, true));
    // Then host_mouse_send (no easy total ordering across vectors -- but the
    // module emits press before motion before wheel, so by the time the wheel
    // events appear at action_exec[1..2], host_mouse_send is already in the
    // mouse-send vector).
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[1], KEYLOC_MOUSE_WHEEL, MOUSE_WHEEL_UP, MOUSE_WHEEL_EVENT, true));
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[2], KEYLOC_MOUSE_WHEEL, MOUSE_WHEEL_UP, MOUSE_WHEEL_EVENT, false));
    EXPECT_TRUE(IsKeyEvent(g_mock.action_exec_calls[3], KEYLOC_MOUSE_BUTTON, 1, MOUSE_BUTTON_EVENT, false));
}

// --- VERSION_REPLY ------------------------------------------------------

TEST_F(NativeMouse, get_version_replies_with_format_and_capability_bits) {
    uint8_t pkt[2] = {kPrefix, kSubGetVer};
    raw_hid_receive(pkt, sizeof(pkt));

    ASSERT_EQ(g_mock.raw_hid_send_calls.size(), 1u);
    const auto &reply = g_mock.raw_hid_send_calls[0].data;
    ASSERT_EQ(reply.size(), 32u);
    EXPECT_EQ(reply[0], kPrefix);
    EXPECT_EQ(reply[1], kSubVerReply);
    EXPECT_EQ(reply[2], 1u); // PROTOCOL_MAJOR
    EXPECT_EQ(reply[3], 0u); // PROTOCOL_MINOR

    // Capability bitmap: SUB_GET_VERSION (0x00) and SUB_PING (0x01)
    // -> byte 4, bits 0+1 = 0x03. SUB_FRAME (0x10) -> byte (4 + 16/8) = 6, bit 0 = 0x01.
    EXPECT_EQ(reply[4], 0x03u);
    EXPECT_EQ(reply[5], 0x00u);
    EXPECT_EQ(reply[6], 0x01u);
    // Remaining capability bytes must be zero.
    for (size_t i = 7; i < reply.size(); ++i) {
        EXPECT_EQ(reply[i], 0u) << "stray byte at offset " << i;
    }
}

// --- PING / PONG --------------------------------------------------------

TEST_F(NativeMouse, ping_echoes_payload_as_pong) {
    uint8_t pkt[5] = {kPrefix, kSubPing, 'A', 'B', 'C'};
    raw_hid_receive(pkt, sizeof(pkt));

    ASSERT_EQ(g_mock.raw_hid_send_calls.size(), 1u);
    const auto &reply = g_mock.raw_hid_send_calls[0].data;
    ASSERT_EQ(reply.size(), 32u);
    EXPECT_EQ(reply[0], kPrefix);
    EXPECT_EQ(reply[1], kSubPong);
    EXPECT_EQ(reply[2], 'A');
    EXPECT_EQ(reply[3], 'B');
    EXPECT_EQ(reply[4], 'C');
    for (size_t i = 5; i < reply.size(); ++i) {
        EXPECT_EQ(reply[i], 0u);
    }
}

TEST_F(NativeMouse, ping_with_no_payload_pongs_with_empty_body) {
    uint8_t pkt[2] = {kPrefix, kSubPing};
    raw_hid_receive(pkt, sizeof(pkt));

    ASSERT_EQ(g_mock.raw_hid_send_calls.size(), 1u);
    const auto &reply = g_mock.raw_hid_send_calls[0].data;
    EXPECT_EQ(reply[0], kPrefix);
    EXPECT_EQ(reply[1], kSubPong);
    for (size_t i = 2; i < reply.size(); ++i) {
        EXPECT_EQ(reply[i], 0u);
    }
}
