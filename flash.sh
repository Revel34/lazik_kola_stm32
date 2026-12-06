#!/usr/bin/env bash
# Wgrywanie przez USB DFU (jedyna metoda na tej płytce).
#  1. Zworka H1 na piny 1-2 (BOOT0, nóżka 61 = 3.3 V), podłącz USB-C, wciśnij NRST (lub włącz zasilanie).
#     `lsusb` musi pokazać 0483:df11 (STM Device in DFU Mode).
#  2. ./flash.sh            (wgrywa build/Release/lazik_kola_stm32.elf i weryfikuje)
#  3. Zworka H1 na piny 2-3 (BOOT0 przez 10k do GND) i wciśnij NRST — startuje program.
# Firmware NIGDY nie zmienia option bytes, więc zworka BOOT0 zawsze działa.
set -euo pipefail
cd "$(dirname "$0")"
P=/opt/st/stm32cubeide_2.2.0/plugins/com.st.stm32cube.ide.mcu.externaltools.cubeprogrammer.linux64_2.2.500.202603051304/tools/bin/STM32_Programmer_CLI
ELF="${1:-build/Release/lazik_kola_stm32.elf}"
[ -f "$ELF" ] || { echo "Brak $ELF — najpierw ./build.sh"; exit 1; }
lsusb | grep -q "0483:df11" || { echo "Nie widzę STM32 w trybie DFU (0483:df11). Zworka H1 na 1-2 i wciśnij NRST."; exit 1; }
"$P" -c port=usb1 -d "$ELF" -v
echo "Wgrane. Przełóż zworkę H1 na 2-3 (GND) i wciśnij NRST."
