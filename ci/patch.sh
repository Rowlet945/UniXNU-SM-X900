#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-2-Clause-Patent
set -euo pipefail
cd "$(dirname "$0")/.."
patch_file="$PWD/x900-drivers.patch"
upstream=https://raw.githubusercontent.com/Jakjjeong/UniXNU-gts8wifi/61fc5800ab343ad02a863445f16d7fd04456113b
work=$(mktemp -d "${TMPDIR:-/tmp}/x900.XXXXXXXX")
cd "$work"
mkdir package
trap 'rm -f package/{Gts8TouchProbe,Gts8UsbHost,LegacyDisplayProbe27,SourceStorage}.cpp; rmdir package; cd ..; rmdir "$work"' EXIT

source_file() {
    local file="package/$1.cpp"
    curl -qfsS --proto '=https' --max-time 45 --retry 2 "$upstream/$file" -o "$file"
    test "$(git hash-object --no-filters "$file")" = "$2"
}
source_file Gts8TouchProbe 2b034b62b72708caa08fb40aaf9a925ef1377877
source_file Gts8UsbHost 0c19188dee9b83b04be4cb2db5fcc03b7dabb108
source_file LegacyDisplayProbe27 68719bac02b96c97a15ea5431393e204cba1e2e2
source_file SourceStorage f032fb3d1cf3ad7515560f6d332e29d9b76c5464
git -c core.autocrlf=false apply --whitespace=error "$patch_file"
shasum -a 256 -c - <<'SUMS'
00093ae9e8b538853324370ad534c2590c9d7c75ede0497422c109a154ba913b  package/Gts8TouchProbe.cpp
742d93be62b2529735e72c59232323f9252b67a7dabe5901a9d0ad8e2cd2398b  package/Gts8UsbHost.cpp
e4fe5fef49f4bc16b02f97b4f0870a96c1460c2118ab9f70e980313bb160527b  package/LegacyDisplayProbe27.cpp
98bc6b4669a4e8a4511cb8168352ad80f4758a81829860b766d14cefb8fff9ad  package/SourceStorage.cpp
SUMS
