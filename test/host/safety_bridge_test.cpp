#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

#include "SafetyBridge.h"
#include "cobs.h"

namespace {
constexpr uint32_t MS = 1000;

void accept(SafetyBridge& bridge, uint32_t now, bool enabled, int16_t throttle,
            int16_t pitch = 0, int16_t roll = 0, int16_t yaw = 0,
            uint8_t aux = SERIAL_RC_ARM_AUX_MASK) {
    bridge.accept(now, enabled, throttle, pitch, roll, yaw, aux);
}

void arm(SafetyBridge& bridge, uint32_t& now) {
    accept(bridge, now, true, 0, 0, 0, 0, 0);
    now += 20 * MS;
    accept(bridge, now, true, 0);
    assert(bridge.step(now).mode == FB_MODE_ARMED);
}

SafetyOutput run(SafetyBridge& bridge, uint32_t& now, uint32_t duration_ms,
                 int16_t throttle, int16_t pitch, int16_t roll, int16_t yaw,
                 bool feed = true) {
    SafetyOutput output{};
    const uint32_t end = now + duration_ms * MS;
    uint32_t next_rx = now;
    while (now < end) {
        now += 5 * MS;
        if (feed && static_cast<int32_t>(now - next_rx) >= 0) {
            accept(bridge, now, true, throttle, pitch, roll, yaw);
            next_rx = now + 100 * MS;
        }
        output = bridge.step(now);
    }
    return output;
}

std::vector<uint8_t> serial_frame(bool enabled, int16_t throttle,
                                  int16_t pitch, int16_t roll, int16_t yaw,
                                  uint8_t aux) {
    CobsPayload<32> payload;
    payload.Append(uint8_t{1}, uint32_t{1} << FB_COMMAND_SET_SERIAL_RC,
                   uint8_t(enabled), throttle, pitch, roll, yaw, aux);
    const auto package = payload.Encode();
    return {package.data, package.data + package.length};
}

void feed(CobsReaderBuffer& reader, const std::vector<uint8_t>& bytes) {
    for (uint8_t byte : bytes) {
        reader.AppendToBuffer(static_cast<char>(byte));
    }
}

bool consume_serial_frame(CobsReaderBuffer& reader, SafetyBridge& bridge,
                          uint32_t now) {
    uint8_t message_type;
    uint32_t mask;
    if (!reader.ParseInto(message_type, mask) || message_type != 1 ||
        !(mask & (uint32_t{1} << FB_COMMAND_SET_SERIAL_RC))) {
        return false;
    }

    uint8_t enabled;
    int16_t throttle;
    int16_t pitch;
    int16_t roll;
    int16_t yaw;
    uint8_t aux;
    if (!reader.ParseInto(enabled, throttle, pitch, roll, yaw, aux)) {
        return false;
    }
    bridge.accept(now, enabled != 0, throttle, pitch, roll, yaw, aux);
    return true;
}
}  // namespace

int main() {
    SafetyBridge bridge;
    assert(bridge.ready());
    assert(!bridge.has_input());
    SafetyOutput output = bridge.step(0);
    assert(output.mode == FB_MODE_DISARMED);
    assert(output.aux_mask == 0 && output.throttle == 0 && output.pitch == 0 &&
           output.roll == 0 && output.yaw == 0);

    SafetyBridge ownership;
    assert(!ownership.has_input());
    accept(ownership, 0, false, 1000);
    assert(ownership.has_input());
    output = ownership.step(0);
    assert(output.mode == FB_MODE_DISARMED && output.aux_mask == 0 &&
           output.throttle == 0);

    accept(bridge, 5 * MS, true, 0);
    assert(bridge.has_input());
    assert(bridge.step(10 * MS).mode == FB_MODE_DISARMED);

    uint32_t now = 20 * MS;
    arm(bridge, now);
    accept(bridge, now + 5 * MS, true, -200, -30000, 30000, -30000);
    output = bridge.step(now + 10 * MS);
    assert(output.throttle == 0);
    assert(output.pitch < 0 && output.roll > 0 && output.yaw < 0);

    now += 10 * MS;
    output = run(bridge, now, 4000, 32000, -30000, 30000, -30000);
    assert(output.mode == FB_MODE_ARMED);
    assert(output.throttle == 3072);
    assert(output.pitch == -683 && output.roll == 683 && output.yaw == -683);
    assert(output.aux_mask == SERIAL_RC_ARM_AUX_MASK);

    const uint32_t last_rx = now;
    output = bridge.step(last_rx + 250 * MS);
    assert(output.mode == FB_MODE_FAILSAFE);
    assert(output.aux_mask == SERIAL_RC_ARM_AUX_MASK);
    assert(output.throttle < 3072);

    now = last_rx + 250 * MS;
    output = run(bridge, now, 4000, 2000, 0, 0, 0, false);
    assert(output.mode == FB_MODE_DISARMED);
    assert(output.aux_mask == 0 && output.throttle == 0);

    accept(bridge, now + 10 * MS, true, 0);
    assert(bridge.step(now + 15 * MS).mode == FB_MODE_DISARMED);
    accept(bridge, now + 20 * MS, true, 0, 0, 0, 0, 0);
    accept(bridge, now + 40 * MS, true, 0);
    assert(bridge.step(now + 40 * MS).mode == FB_MODE_ARMED);

    accept(bridge, now + 50 * MS, false, 2000);
    output = bridge.step(now + 50 * MS);
    assert(output.mode == FB_MODE_DISARMED && output.aux_mask == 0 &&
           output.throttle == 0);
    accept(bridge, now + 70 * MS, true, 0);
    assert(bridge.step(now + 70 * MS).mode == FB_MODE_ARMED);
    accept(bridge, now + 80 * MS, true, 1000, 0, 0, 0, 0);
    output = bridge.step(now + 80 * MS);
    assert(output.mode == FB_MODE_DISARMED && output.aux_mask == 0);

    SafetyBridge wrapped;
    uint32_t wrap_now = UINT32_MAX - 30 * MS;
    arm(wrapped, wrap_now);
    for (unsigned i = 0; i < 80; ++i) {
        wrap_now += 5 * MS;
        if (i % 20 == 0) {
            accept(wrapped, wrap_now, true, i == 0 ? 0 : 1000);
        }
        output = wrapped.step(wrap_now);
    }
    assert(wrap_now < 500 * MS);
    assert(output.mode == FB_MODE_ARMED);
    output = wrapped.step(wrap_now + 250 * MS);
    assert(output.mode == FB_MODE_FAILSAFE);

    SafetyBridge framed;
    CobsReaderBuffer reader;
    auto low = serial_frame(true, 0, 0, 0, 0, 0);
    feed(reader, low);
    assert(consume_serial_frame(reader, framed, 0));
    auto high = serial_frame(true, 0, 0, 0, 0, SERIAL_RC_ARM_AUX_MASK);
    feed(reader, high);
    assert(consume_serial_frame(reader, framed, 20 * MS));
    assert(framed.step(20 * MS).mode == FB_MODE_ARMED);
    auto target = serial_frame(true, 1000, -200, 200, 100,
                               SERIAL_RC_ARM_AUX_MASK);
    feed(reader, target);
    assert(consume_serial_frame(reader, framed, 40 * MS));
    output = framed.step(100 * MS);
    assert(output.mode == FB_MODE_ARMED);

    auto rejected = serial_frame(true, 3000, 600, 600, 600,
                                 SERIAL_RC_ARM_AUX_MASK);
    rejected[2] ^= 0x20;
    feed(reader, rejected);
    assert(!reader.IsDone());
    output = framed.step(150 * MS);
    assert(output.mode == FB_MODE_ARMED);
    assert(output.pitch <= 200);
    output = framed.step(250 * MS);
    assert(output.mode == FB_MODE_FAILSAFE);

    std::cout << "safety bridge tests passed\n";
}
