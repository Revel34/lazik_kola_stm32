#!/usr/bin/env bash
# Build firmu z shella (to samo, co CubeIDE / VS Code z CMake).
# Użycie: ./build.sh [Debug|Release]   (domyślnie Release)
set -euo pipefail
cd "$(dirname "$0")"
ST=/opt/st/stm32cubeide_2.2.0/plugins
export PATH="$ST/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.14.3.rel1.linux64_1.0.100.202602081740/tools/bin:$ST/com.st.stm32cube.ide.mcu.externaltools.ninja.linux64_1.1.200.202605200953/tools/bin:$PATH"
CFG="${1:-Release}"
python3 tools/check_pinout.py
cmake --preset "$CFG" >/dev/null
cmake --build --preset "$CFG"
arm-none-eabi-objcopy -O ihex "build/$CFG/lazik_kola_stm32.elf" "build/$CFG/lazik_kola_stm32.hex"
echo "OK: build/$CFG/lazik_kola_stm32.elf (+ .hex)"
