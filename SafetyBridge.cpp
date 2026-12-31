#include "SafetyBridge.h"

SafetyBridge::SafetyBridge() {
    if (fb_core_abi_version() != FB_CORE_ABI_VERSION) {
        return;
    }

    FbLimits limits;
    fb_core_limits_default(&limits);
    ready_ = fb_core_init(&core_, &limits) != 0;
}

void SafetyBridge::accept(uint32_t now_us, bool enabled, int16_t throttle,
                          int16_t pitch, int16_t roll, int16_t yaw,
                          uint8_t aux_mask) {
    if (!ready_) {
        return;
    }

    has_input_ = true;
    const FbSetpoint setpoint{throttle, pitch, roll, yaw};
    const bool arm_request = enabled && (aux_mask & SERIAL_RC_ARM_AUX_MASK);
    fb_core_on_setpoint(&core_, now_us, &setpoint, arm_request);
}

SafetyOutput SafetyBridge::step(uint32_t now_us) {
    FbSetpoint output{};
    uint8_t current_mode = FB_MODE_DISARMED;
    if (ready_) {
        current_mode = fb_core_step(&core_, now_us, &output);
    }

    const uint8_t aux_mask =
        (current_mode == FB_MODE_ARMED || current_mode == FB_MODE_FAILSAFE)
            ? SERIAL_RC_ARM_AUX_MASK
            : 0;
    return {output.throttle, output.pitch, output.roll, output.yaw, aux_mask,
            current_mode};
}

uint8_t SafetyBridge::mode() const {
    return ready_ ? fb_core_mode(&core_) : FB_MODE_DISARMED;
}

bool SafetyBridge::ready() const {
    return ready_;
}

bool SafetyBridge::has_input() const {
    return has_input_;
}
