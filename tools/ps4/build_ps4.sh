#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD_DIR="${1:-${ROOT_DIR}/build-ps4}"

export OO_PS4_TOOLCHAIN="${OO_PS4_TOOLCHAIN:-/opt/OpenOrbis-PS4-Toolchain}"

echo "=== Configuring Rayman 2 for PlayStation 4 (OpenOrbis) ==="
cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -G Ninja \
  --toolchain "${ROOT_DIR}/tools/ps4-orbis.cmake" \
  -DCMAKE_BUILD_TYPE=Release

echo "=== Building Rayman 2 PS4 ELF, eboot.bin, and PKG ==="
cmake --build "${BUILD_DIR}"

if command -v llvm-readelf >/dev/null 2>&1; then
  READELF="llvm-readelf"
elif [ -x /opt/homebrew/opt/llvm/bin/llvm-readelf ]; then
  READELF="/opt/homebrew/opt/llvm/bin/llvm-readelf"
else
  READELF=""
fi

if [ -n "${READELF}" ] && [ -f "${BUILD_DIR}/Rayman2.oelf" ]; then
  GLOB_DAT="$("${READELF}" -r "${BUILD_DIR}/Rayman2.oelf" | grep -c R_X86_64_GLOB_DAT || true)"
  echo "=== Relocations check: R_X86_64_GLOB_DAT=${GLOB_DAT} ==="
  if [ "${GLOB_DAT}" != "0" ]; then
    echo "ERROR: Unexpected R_X86_64_GLOB_DAT relocations in Rayman2.oelf!" >&2
    exit 1
  fi
fi

echo ""
echo "=== Build complete! ==="
ls -lh "${BUILD_DIR}"/*.pkg "${BUILD_DIR}/ps4_pkg/eboot.bin"
