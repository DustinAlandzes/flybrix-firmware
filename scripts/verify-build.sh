#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
stabilization="${1:-$root/../flybrix-stabilization}"
[ "$#" -le 1 ] || { echo "usage: $0 [path-to-flybrix-stabilization]" >&2; exit 2; }
[ -f "$stabilization/Cargo.toml" ] || { echo "stabilization workspace not found: $stabilization" >&2; exit 1; }

export FLYBRIX_STABILIZATION_DIR="$stabilization"
tool_root="${FLYBRIX_TOOL_DIR:-$root/../.tools/flybrix}"
export CARGO_HOME="${FLYBRIX_CARGO_HOME:-$tool_root/cargo}"
export RUSTUP_HOME="${FLYBRIX_RUSTUP_HOME:-$tool_root/rustup}"
export PATH="$CARGO_HOME/bin:$PATH"
export PLATFORMIO_CORE_DIR="${PLATFORMIO_CORE_DIR:-$tool_root/platformio}"
pio="${PLATFORMIO:-$root/../.venvs/flybrix/bin/pio}"
toolchain="$PLATFORMIO_CORE_DIR/packages/toolchain-gccarmnoneeabi-teensy/bin"

"$stabilization/scripts/gen-header.sh" --check
"$stabilization/scripts/check-firmware-contract.sh" "$root"

"$pio" run -d "$root" -e teensy31 -t clean
"$pio" run -d "$root" -e teensy31

elf="$root/.pio/build/teensy31/firmware.elf"
map="$root/.pio/build/teensy31/program.map"
[ -s "$elf" ] || { echo "missing firmware ELF: $elf" >&2; exit 1; }
[ -s "$map" ] || { echo "missing firmware map: $map" >&2; exit 1; }

attributes="$($toolchain/arm-none-eabi-readelf -A "$elf")"
printf '%s\n' "$attributes"
grep -q 'Tag_CPU_arch: v7E-M' <<<"$attributes"
grep -q 'Tag_THUMB_ISA_use: Thumb-2' <<<"$attributes"
if grep -q 'Tag_ABI_VFP_args' <<<"$attributes"; then
    echo "firmware unexpectedly uses a hard-float ABI" >&2
    exit 1
fi

sections="$($toolchain/arm-none-eabi-size -A "$elf")"
printf '%s\n' "$sections"
section_size() {
    awk -v wanted="$1" '$1 == wanted { print $2; found = 1 } END { if (!found) print 0 }' <<<"$sections"
}

flash=$(( $(section_size .text) + $(section_size .fini) + $(section_size .ARM.exidx) + $(section_size .data) ))
ram=$(( $(section_size .usbdescriptortable) + $(section_size .dmabuffers) + $(section_size .usbbuffers) + $(section_size .data) + $(section_size .bss) ))
baseline_flash=159956
baseline_ram=48692
printf 'baseline flash=%d ram=%d; integrated flash=%d (%+d) ram=%d (%+d)\n' \
    "$baseline_flash" "$baseline_ram" "$flash" "$((flash - baseline_flash))" \
    "$ram" "$((ram - baseline_ram))"
(( flash <= 262144 )) || { echo "firmware exceeds Teensy 3.2 flash" >&2; exit 1; }
(( ram <= 65536 )) || { echo "firmware exceeds Teensy 3.2 RAM" >&2; exit 1; }

undefined="$($toolchain/arm-none-eabi-nm -u "$elf")"
if [ -n "$undefined" ]; then
    printf 'undefined symbols in final ELF:\n%s\n' "$undefined" >&2
    exit 1
fi
if $toolchain/arm-none-eabi-nm "$elf" | grep -Eq '(^| )U (fb_core_|__aeabi_|_Unwind_)'; then
    echo "unresolved Rust or runtime symbols remain" >&2
    exit 1
fi

echo "Teensy build, ABI contract, sections, map, and symbols verified"
