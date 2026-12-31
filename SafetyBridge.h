#ifndef SAFETY_BRIDGE_H
#define SAFETY_BRIDGE_H

#include <cstdint>

#include "protocol_contract.h"

struct SafetyOutput final {
    int16_t throttle;
    int16_t pitch;
    int16_t roll;
    int16_t yaw;
    uint8_t aux_mask;
    uint8_t mode;
};

class SafetyBridge final {
   public:
    SafetyBridge();

    void accept(uint32_t now_us, bool enabled, int16_t throttle, int16_t pitch,
                int16_t roll, int16_t yaw, uint8_t aux_mask);
    SafetyOutput step(uint32_t now_us);

    uint8_t mode() const;
    bool ready() const;
    bool has_input() const;

   private:
    FbCore core_{};
    bool ready_{false};
    bool has_input_{false};
};

#endif
