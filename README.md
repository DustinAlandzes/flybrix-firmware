# flybrix-firmware

Flybrix is currently shipping with version 1.5.1 installed.

## Reproducible Teensy build

The PlatformIO environment targets the Teensy 3.1/3.2 at 96 MHz. It pins the
Teensy platform to 4.18.0, SdFat to commit
`11d6d9ccf4aafce4ec22c21c81d6e3bcd58da74b` (1.0.5), and Teensy ADC to tag
`8.0.0` (commit `fa25345e118485e021505434753035573b7be20b`). FastLED and i2c_t3 come from
the pinned Teensy Arduino framework 1.58.

The pre-build hook compiles the sibling `flybrix-stabilization` workspace for
`thumbv7em-none-eabi` and links its `flybrix-core` static library through the
generated C ABI header. C++ continues to own sensors, AHRS, PID control, motor
mixing/PWM, and BLE setup. Rust only conditions parsed serial setpoints and
provides the arming interlock and command-silence watchdog.

Use the project-local virtual environment and package directory:

```bash
export FLYBRIX_STABILIZATION_DIR=/projects/sandbox/flybrix-stabilization
export PLATFORMIO_CORE_DIR=/projects/sandbox/.tools/flybrix/platformio
/projects/sandbox/.venvs/flybrix/bin/pio run -d /projects/sandbox/flybrix-firmware -e teensy31
```

Run the non-hardware checks with:

```bash
cd /projects/sandbox/flybrix-firmware
scripts/host-tests.sh /projects/sandbox/flybrix-stabilization
scripts/verify-build.sh /projects/sandbox/flybrix-stabilization
```

`verify-build.sh` performs a clean link, checks the generated header and shared
protocol constants, verifies the Cortex-M4 soft-float ELF attributes, reports
map/section sizes against the pre-integration baseline, and rejects unresolved
symbols.

USB accepts the same binary COBS command stream as BLE for local bench testing.
After it consumes a complete USB command, USB switches to the binary telemetry
mirror. BLE remains configured as the existing pass-through UART. Safety uses
accepted-command silence rather than a BLE connection-state signal.

## Hardware boundary

The checks above stop before hardware access. A connected Flybrix must still be
used to validate USB and BLE transport behavior, watchdog timing, arming with
props removed, motor direction, tethered thrust, and flight behavior. Do not
upload firmware, connect a transport, or operate motors as part of the host
verification commands. Packet rate and BLE connection interval require hardware
measurement.

## Legacy Arduino setup

The original setup used Arduino 1.8.5, Teensyduino 1.41, Teensy Loader, and
SdFat 1.0.5. In the Arduino IDE, select `Teensy 3.2 / 3.1`, `Serial`, and
`96 MHz (overclock)`.
