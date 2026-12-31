#ifndef PROTOCOL_CONTRACT_H
#define PROTOCOL_CONTRACT_H

#include <cstdint>

#include "flybrix_core.h"

static_assert(FB_CORE_ABI_VERSION == 1, "unexpected Rust safety ABI");
static_assert(FB_COMMAND_SET_SERIAL_RC == 18, "SET_SERIAL_RC command bit changed");
static_assert(FB_SERIAL_RC_BODY_LEN == 10, "SET_SERIAL_RC body size changed");
static_assert(FB_STATE_SAFETY == 27, "safety state bit changed");
static_assert(FB_SAFETY_PROTOCOL_VERSION == 1, "safety protocol version changed");
static_assert(sizeof(FbSetpoint) == 8, "FbSetpoint ABI layout changed");
static_assert(sizeof(FbLimits) == 20, "FbLimits ABI layout changed");
static_assert(sizeof(FbCore) == 48, "FbCore ABI layout changed");
static_assert(sizeof(uint8_t) + 4 * sizeof(int16_t) + sizeof(uint8_t) ==
                  FB_SERIAL_RC_BODY_LEN,
              "SET_SERIAL_RC field layout changed");

constexpr uint8_t SERIAL_RC_ARM_AUX_MASK = 1;

#endif
