# CLAUDE.md

Firmware płytki kół łazika: STM32G474RET3, 4x DRV8701P (PWM IN1/IN2 + nSLEEP), FDCAN2 do ROS 2
przez MAB CANdle (+ MAB PDS 0x064 na tej samej szynie). Pełna dokumentacja: README.md.

## Źródła prawdy
- Piny: arkusz `~/gemini_plan/piny stm - Arkusz1.pdf` (2026-12-06, z numerami nóżek LQFP64) + schemat MCU
  (PB11/PB12 = LED, PB8 = zworka BOOT0 H1, NRST = przycisk; PF0/PF1 = oscylator zamiast kwarcu, nie działa). Zakodowane w `tools/check_pinout.py` i `App/Src/motor_map.c`.
- Protokół: `~/gemini_plan/rover_ws/src/pds_control/include/pds_control/stm_protocol.hpp`
  (+ `test/test_stm_protocol.cpp` — wektory bajtowe skopiowane do `tests/test_can_proto.c`).
- DRV8701: `~/gemini_plan/drv8701.pdf` (SLVSCX5B, Table 2 str. 14, tWAKE 1 ms).
- Pierwotny plan: `~/gemini_plan/plan_dla_claude_stm32.txt`.
- `~/sterowanie_kola_stm32` (stary projekt) i `rover_ws/stm32_ref`: NIE używać (zła konfiguracja;
  stm32_ref zapisuje option bytes i wyłącza zworkę BOOT0).

## Decyzje użytkownika (2026-12-04)
- Brak enkoderów na stałe (`HAS_ENCODERS 0`): tylko OPEN_LOOP, PID = stop + bit błędu, feedback = 0.
- Diagnostyka DRV (nFAULT/SNSOUT/SO) nieużywana; R_SENSE = 5 mΩ na przyszłość.
- Wgrywanie tylko USB DFU -> nigdy nie zapisywać option bytes.
- Domyślnie fast decay. Mapowanie mostek -> koło nieistotne na razie (mostek n = koło n).
- Priorytet: niezawodna komunikacja i PWM dokładnie na pinach z tabeli.

## Stan sprzętu (2026-12-07)
- Na PF0/PF1 omyłkowo zamówiono oscylator zamiast kwarcu 16 MHz; test na rejestrach: brak zegara (ani kwarc, ani bypass).
  **Decyzja użytkownika: płytka docelowo pracuje na wewnętrznym HSI, kod zostaje jak jest.** Firmware startuje z HSI
  (`.ioc`: PLL z HSI), `app_clock_try_hse()` próbuje HSE i zostaje na HSI (LED1 podwójnie, bajt 28 bit 0x80 = stan normalny).
- Sprawdzone na sprzęcie 2026-12-07: CAN z CANdle działa (LED2 świeci ciągle), wszystko działa.
- Diody PB11/PB12 działają, aktywne stanem wysokim. Option bytes OK (nSWBOOT0 = 1, RDP 0).

## Zasady
- Kod CubeMX (`Core/`): zmiany tylko w blokach USER CODE. Peryferia zmieniać w `.ioc` + regeneracja headless
  (README), potem `./build.sh` (uruchamia `check_pinout.py`).
- Czyste moduły w `App/Src` bez HAL, każdy z testem w `tests/`. Stałe tylko w `App/Inc/app_config.h`.
- Przerwania tylko kopiują dane; logika w `app_loop_once()`.

## Komendy
```bash
cd tests && make            # "N checks, 0 failures"
make -C tests compat        # firmware can_proto.c vs rover_ws stm_protocol.hpp
./build.sh [Release|Debug]  # check_pinout + CMake/Ninja z CubeIDE 2.2.0 -> build/<cfg>/lazik_kola_stm32.elf
./flash.sh                  # DFU: zworka H1 1-2, lsusb 0483:df11; potem zworka 2-3 i reset
```
Ten PC nie ma interfejsu CAN — testy magistrali robi użytkownik (CANdle + ROS 2).
