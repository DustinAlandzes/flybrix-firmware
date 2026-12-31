#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
stabilization="${1:-$root/../flybrix-stabilization}"
[ "$#" -le 1 ] || { echo "usage: $0 [path-to-flybrix-stabilization]" >&2; exit 2; }
[ -f "$stabilization/Cargo.toml" ] || { echo "stabilization workspace not found: $stabilization" >&2; exit 1; }

tool_root="${FLYBRIX_TOOL_DIR:-$root/../.tools/flybrix}"
export CARGO_HOME="${FLYBRIX_CARGO_HOME:-$tool_root/cargo}"
export RUSTUP_HOME="${FLYBRIX_RUSTUP_HOME:-$tool_root/rustup}"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

cxx="${CXX:-g++}"
common=(-std=c++14 -Wall -Wextra -Werror -I"$root" -I"$stabilization/include")

"$cxx" "${common[@]}" "$root/test/host/cobs_reader_test.cpp" \
    "$root/cobs.cpp" -o "$tmp/cobs_reader_test"
"$tmp/cobs_reader_test"

(
    cd "$stabilization"
    "$CARGO_HOME/bin/cargo" build -p flybrix-core
)
"$cxx" "${common[@]}" "$root/test/host/safety_bridge_test.cpp" \
    "$root/SafetyBridge.cpp" "$root/cobs.cpp" \
    "$stabilization/target/debug/libflybrix_core.a" \
    -lpthread -ldl -lm -o "$tmp/safety_bridge_test"
"$tmp/safety_bridge_test"
