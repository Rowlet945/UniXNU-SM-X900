#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-2-Clause-Patent
set -euo pipefail
ulimit -c 0
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/board.XXXXXXXX")
trap 'rm -f "$out/test" "$out/driver.o" && rmdir "$out"' EXIT
compiler=$(xcrun --find clang++)
flags=(-std=c++17 -O2 -Wall -Wextra -Werror)

case "${1:-}" in
  host)
    for name in goodix desktop; do
      "$compiler" "${flags[@]}" -UNDEBUG "package/tests/gts8u_$name.cpp" -o "$out/test"
      "$out/test"
    done
    ;;
  arm64e)
    # The kernel uses an iOS platform triple. Only compiler headers are needed.
    unset SDKROOT
    "$compiler" "${flags[@]}" -target arm64e-apple-ios27.0 -ffreestanding \
      -fno-exceptions -fno-rtti -nostdinc -isystem "$("$compiler" -print-resource-dir)/include" \
      -c ci/arm64e.cpp -o "$out/driver.o"
    # Little-endian MH_MAGIC_64, CPU_TYPE_ARM64, ARM64E, MH_OBJECT.
    # The upper byte of the CPU subtype holds ABI capability flags.
    header=$(od -An -N 16 -t x1 "$out/driver.o" | tr -d '[:space:]')
    [[ "$header" == cffaedfe0c000001020000??01000000 ]]
    ;;
  *) exit 2 ;;
esac
