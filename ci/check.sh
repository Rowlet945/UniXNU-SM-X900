#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-2-Clause-Patent
set -euo pipefail
exec 3>&1 >/dev/null 2>&1
ulimit -c 0
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/board.XXXXXXXX")
trap 'rm -f "$out/goodix" "$out/desktop" "$out/big" "$out/driver.o" "$out/errors" && rmdir "$out"' EXIT
compile() {
    local phase=$1
    shift
    if ! "$@" 2>"$out/errors"; then
        # Allow only a fixed stage label and numeric source locations.
        printf '%s compilation failed\n' "$phase" >&3
        awk -F: '$2 ~ /^[0-9]+$/ && $3 ~ /^[0-9]+$/ && /error:/ {
            printf "line %d, column %d\n", $2, $3
            if (++n == 3) exit
        }' "$out/errors" >&3
        exit 1
    fi
}
flags=(-std=c++17 -O2 -Wall -Wextra -Werror)

case "${1:-}" in
  host)
    sdk=$(xcrun --sdk macosx --show-sdk-path)
    for name in goodix desktop big; do
      compile "$name" xcrun --sdk macosx clang++ -isysroot "$sdk" "${flags[@]}" \
          -UNDEBUG "package/tests/gts8u_$name.cpp" -o "$out/$name"
      "$out/$name" || { printf '%s synthetic test failed\n' "$name" >&3; exit 1; }
    done
    ;;
  arm64e)
    # The kernel uses an iOS platform triple. Only compiler headers are needed.
    unset SDKROOT
    compiler=$(xcrun --find clang++)
    compile arm64e "$compiler" "${flags[@]}" -target arm64e-apple-ios27.0 -ffreestanding \
      -fno-exceptions -fno-rtti -nostdinc -isystem "$("$compiler" -print-resource-dir)/include" \
      -c ci/arm64e.cpp -o "$out/driver.o"
    # Little-endian MH_MAGIC_64, CPU_TYPE_ARM64, ARM64E, MH_OBJECT.
    # The upper byte of the CPU subtype holds ABI capability flags.
    header=$(od -An -N 16 -t x1 "$out/driver.o" | tr -d '[:space:]')
    [[ "$header" == cffaedfe0c000001020000??01000000 ]]
    ;;
  *) exit 2 ;;
esac
