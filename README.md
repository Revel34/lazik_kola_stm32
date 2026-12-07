# lazik_kola_stm32 — firmware płytki kół (STM32G474RET3 + 4x DRV8701P)

Firmware płytki napędu 4-kołowego łazika skid-steer. Odbiera komendy jazdy z ROS 2
(`~/gemini_plan/rover_ws`, węzeł `rover_can_node`) po CAN-FD przez MAB CANdle i steruje
czterema mostkami DRV8701P. Na tej samej magistrali pracuje MAB PDS (ID `0x064`).

Etap 1: **otwarta pętla, bez enkoderów** (płytka ich nie ma). Pozycja i prędkość kół w ramkach
zwrotnych są zawsze 0.

## Szybki start

```bash
cd tests && make          # testy logiki na PC, oczekiwane: "N checks, 0 failures"
make -C tests compat      # test krzyżowy z prawdziwym stm_protocol.hpp z rover_ws
./build.sh                # sprawdzenie pinów + build -> build/Release/lazik_kola_stm32.elf/.hex
./flash.sh                # wgranie przez USB DFU (instrukcja niżej)
```

`build.sh` najpierw uruchamia `tools/check_pinout.py`. Jeśli konfiguracja pinów, zegarów lub CAN
odbiega od tabeli PCB, build się nie wykona.

## Wgrywanie (USB DFU, zworka H1)

| Zworka H1 | BOOT0 (PB8) | Co startuje |
|---|---|---|
| 1-2 | +3.3 V (nóżka 61) | bootloader ST (USB DFU) |
| 2-3 | przez R48 10k do GND | firmware z flash |

1. Zworka na **1-2** (3.3 V), USB-C do PC, wciśnij **NRST** (lub włącz zasilanie). `lsusb` pokazuje `0483:df11`.
2. `./flash.sh`
3. Zworka na **2-3** (GND), wciśnij **NRST**. Dioda LED1 zaczyna mrugać (1 Hz albo podwójnie — patrz „Diody”).

Firmware **nigdy nie zapisuje option bytes**, więc zworka zawsze działa (pilnuje tego `check_pinout.py`).
Uwaga: wcześniejszy firmware z `rover_ws/stm32_ref` zmieniał option bytes (nSWBOOT0 = 0), co wyłącza
zworkę. Jeśli płytka nie wchodzi w DFU mimo zworki 1-2, potrzebny jest ST-Link na SWD (PA13/PA14)
i przywrócenie `nSWBOOT0 = 1`.

## Piny (`~/gemini_plan/piny stm - Arkusz1.pdf` 2026-12-06 + schemat MCU)

| Funkcja | Pin | Nóżka LQFP64 | Peryferium | Uwagi |
|---|---|---|---|---|
| Mostek 1 IN1 / IN2 | PC8 / PC9 | 40 / 41 | TIM8 CH3 / CH4 (AF4) | PWM 20 kHz |
| Mostek 1 nSLEEP | PB9 | 62 | GPIO out | start LOW |
| Mostek 2 IN1 / IN2 | PC6 / PC7 | 38 / 39 | TIM8 CH1 / CH2 (AF4) | |
| Mostek 2 nSLEEP | PB1 | 25 | GPIO out | |
| Mostek 3 IN1 / IN2 | PA0 / PA1 | 12 / 13 | TIM5 CH1 / CH2 (AF2) | |
| Mostek 3 nSLEEP | PB0 | 24 | GPIO out | |
| Mostek 4 IN1 / IN2 | PA8 / PA9 | 42 / 43 | TIM1 CH1 / CH2 (AF6) | |
| Mostek 4 nSLEEP | PB2 | 26 | GPIO out | |
| CAN RX / TX | PB5 / PB6 | 58 / 59 | **FDCAN2** (AF9) | na schemacie sieć nazywa się `STM32_CAN1_*`, ale na PB5/PB6 jest tylko FDCAN2 |
| STATUS_LED1 / LED2 | PB11 / PB12 | 33 / 34 | GPIO out | ze schematu MCU (nie ma ich w arkuszu PDF); diagnostyka, patrz niżej |
| Zworka BOOT0 | PB8-BOOT0 | 61 | — | 3.3 V = DFU, GND = start programu |
| Reset | NRST | 7 | — | przycisk |
| Zegar zewnętrzny | PF0 / PF1 | 5 / 6 | — | w arkuszu „kwarc 16 MHz”, ale na płytce omyłkowo jest **oscylator**; nie daje zegara — **firmware pracuje na wewnętrznym HSI**, patrz „Zegar” |
| USB D- / D+ | PA11 / PA12 | 45 / 46 | — | nieużywane przez firmware |
| SWD | PA13 / PA14 | 49 / 50 | | gdyby był ST-Link |

Nieużywane, zostają w stanie po resecie: nFAULT/SNSOUT/SO wszystkich mostków (PA5, PA7, PA3, PA4,
PC14, PC15, PC13, PC2, PC3, PA2, PC1, PC0), USB (PA11/PA12), PB8-BOOT0, PA15/PB7 (I2C), PC10 (`RESET`),
PC4 (`VSENSE_BATT`), PA10.

### Zegar

`SystemClock_Config()` startuje z wewnętrznego HSI 16 MHz -> PLL (M/2, N×40, R/2) -> SYSCLK 160 MHz,
FDCAN z PLLQ = 80 MHz. Zaraz potem `app_clock_try_hse()` ([App/Src/app_clock.c](App/Src/app_clock.c))
próbuje przełączyć PLL na kwarc HSE 16 MHz (te same dzielniki, te same częstotliwości). Jeśli kwarc nie
wystartuje w 100 ms, firmware zostaje na HSI: LED1 mruga podwójnie, a bajt 28 ramki stanu ma bit 0x80.
LSE wyłączone. Wyłączenie próby: `CLOCK_TRY_HSE 0` w `app_config.h`.

**Stan płytki (2026-12-07): docelowo pracuje na wewnętrznym HSI.** Na PF0/PF1 zamiast kwarcu omyłkowo
zamówiono oscylator. Test (osobny program na rejestrach) nie wykrył żadnego zegara ani w trybie kwarcu, ani
w trybie bypass, więc firmware zostaje na HSI — **LED1 mrugająca podwójnie i bit 0x80 w bajcie 28 to na tej
płytce stan normalny, nie błąd.** Decyzja: tak zostaje (próba HSE w kodzie nie przeszkadza, wydłuża start
o ok. 100 ms). HSI ma dokładność ok. ±1% w pełnym zakresie temperatur; CAN 1 Mbit/s z CANdle i PDS
działa (sprawdzone na sprzęcie 2026-12-07).
`HAL_PWREx_DisableUCPDDeadBattery()` jest wywoływane w `HAL_MspInit()` (inaczej pull-down 5.1k na PB6
ściągałby CAN TX).

Przypisanie mostków do timerów jest w jednym miejscu: [App/Src/motor_map.c](App/Src/motor_map.c).

## Sterowanie mostkami DRV8701P

- PWM 20 kHz (TIM PSC 0, ARR 7999), preload ARR i CCR włączony.
- **Fast decay** (domyślnie): do przodu IN1 = PWM, IN2 = 0; do tyłu odwrotnie; 0 = wybieg (00).
  Slow decay (IN1 = 1, IN2 = !PWM, 0 = hamowanie) przez `DRV8701_DECAY_MODE` w `app_config.h`.
- nSLEEP: SLEEP -> komenda jazdy -> nSLEEP = 1 i 2 ms czekania (tWAKE) z PWM = 0 -> ACTIVE.
  Brak komend przez 500 ms, X_STOP, PID, zły tryb lub bus-off -> PWM = 0, potem nSLEEP = 0.
- Kinematyka skid-steer: prawe koła `v + ω·0.21`, lewe `v − ω·0.21`; duty = v / `OPEN_LOOP_V_MAX_MPS`,
  nasycenie `MOTOR_MAX_DUTY` (0.85), rampa `DUTY_SLEW_PER_STEP` (0.08 na 20 ms).

## Protokół CAN-FD (zgodny z `stm_protocol.hpp`)

1 Mbit/s nominal, 1 Mbit/s data, ramki FD bez BRS, 11-bit ID, little-endian. Sprzętowy filtr przyjmuje
tylko `0x100..0x104` (ramki PDS nie wywołują przerwań).

| Kierunek | ID | Długość | Zawartość |
|---|---|---|---|
| ROS -> STM | 0x100 | 8 B | int16 lin_x [m/s·1000], int16 lin_y (ignorowane), int16 mode (0 = OPEN_LOOP, 1000 = PID, 2000 = X_STOP, ±100), int16 ang_z [rad/s·1000] |
| STM -> ROS | 0x100 | 32 B | odpowiedź na **każdą** poprawną komendę, natychmiast (CANdle słucha tylko ~2 ms) |
| ROS -> STM | 0x101..0x104 | dowolna | poll koła 1..4 |
| STM -> ROS | 0x101..0x104 | 8 B | int16 steering = 0, int32 pozycja = 0, int16 prędkość = 0 |

Ramka 32 B: koło i (0 = RF, 1 = RR, 2 = LF, 3 = LR) pod offsetem 6·i: int32 pozycja + int16 prędkość
(zera, brak enkoderów). Bajty diagnostyczne:

| Bajt | Znaczenie |
|---|---|
| 24 | `0xA0` \| bit0 mostki wybudzone \| bit1 błąd (PID bez enkoderów / zły tryb) \| bit2 brak komend (timeout) |
| 25 | nFAULT/SNSOUT — 0 (diagnostyka wyłączona) |
| 26 | tryb ostatniej komendy (0, 1, 2, 0xFF = nieprawidłowy) |
| 27 | licznik bus-off |
| 28 | przyczyna resetu: 0x01 IWDG, 0x02 programowy, 0x04 pin NRST, 0x08 zasilanie, 0x10 inny; **0x80 = zegar z HSI** (na obecnej płytce zawsze ustawiony — stan normalny) |
| 29 | licznik odebranych komend (mod 256) |
| 30 | stan mostków: 0 SLEEP, 1 WAKING, 2 ACTIVE |
| 31 | zgubione ramki RX/TX |

ROS (`decodeState`) czyta tylko bajty 0..24 i bit0 bajtu 24.

### Ustawienia po stronie ROS (`rover_can.yaml`)

```yaml
can_datarate_kbps: 1000
stm_response_size: 32        # firmware odsyła ramkę 32 B na każdą komendę
poll_stm_feedback: false     # poll 0x101..0x104 niepotrzebny
stm_control_mode: 0          # OPEN_LOOP — PID bez enkoderów jest odrzucany
```

Bez enkoderów `/stm/wheel_states` ma same zera, więc odometria z kół w ROS nie ma sensu.
`/stm/status` pokazuje `link_alive: true` i `hw_outputs_enabled` na podstawie ramki 32 B.

## Diody

| Dioda | Wzór | Znaczenie |
|---|---|---|
| LED1 (PB11) | 1 Hz (pół sekundy świeci) | pętla główna działa, zegar z kwarcu |
| LED1 | podwójne mrugnięcie co 1 s | pętla główna działa, zegar z wewnętrznego HSI — **normalny stan obecnej płytki** |
| LED1 | nie mruga | firmware stoi / nie wystartował (zworka H1 na 3.3 V = tryb DFU?) |
| LED2 (PB12) | krótki błysk co 1 s | brak komend 0x100 |
| LED2 | świeci ciągle | komendy przychodzą |
| LED2 | szybko 5 Hz | błąd: bus-off w ostatnich 2 s, CAN nie wystartował, PID lub zły tryb |

Jeśli diody świecą odwrotnie, zmień `LED_ACTIVE_HIGH` w `app_config.h`.

## Bezpieczeństwo

- Po resecie i do pierwszej komendy: nSLEEP = LOW, PWM = 0.
- Timeout komend 500 ms (ROS sam wysyła X_STOP po 200 ms bez `/stm/cmd_vel`).
- PID bez enkoderów nigdy nie jest wykonywany (koła stoją, bit błędu).
- Bus-off: mostki od razu usypiane, kontroler restartowany; po 10 bus-off z rzędu bez poprawnej ramki
  firmware przestaje karmić IWDG -> reset MCU.
- IWDG ~500 ms, karmiony tylko gdy pętla główna działa, TIM6 tyka i CAN jest zdrowy.
- Przerwania (FDCAN2, TIM6) tylko kopiują dane / liczą tiki.

## Konfiguracja

Wszystko w [App/Inc/app_config.h](App/Inc/app_config.h). Do ustawienia na sprzęcie (`VERIFY ON HARDWARE`):

- `MOTOR_BRIDGE_OF_WHEEL_INIT` — który mostek napędza które koło (domyślnie mostek n = koło n:
  1 = prawy przód, 2 = prawy tył, 3 = lewy przód, 4 = lewy tył),
- `MOTOR_DIR_INVERT_INIT` — odwrócenie kierunku mostka, by `linear.x > 0` kręciło koło do przodu,
- `OPEN_LOOP_V_MAX_MPS` — prędkość koła przy pełnym PWM (PLACEHOLDER 1.0 m/s),
- `LED_ACTIVE_HIGH`.

## Uruchomienie na sprzęcie (checklista)

**A. Bez zasilania 24 V (tylko logika), multimetr/oscyloskop**
1. Wgraj firmware, zworka 2-3, reset. LED1 mruga podwójnie (zegar HSI — normalne na tej płytce), LED2 krótko błyska co sekundę.
2. Zmierz: PB9, PB1, PB0, PB2 (nSLEEP) = 0 V; wszystkie IN1/IN2 = 0 V; PB6 (CAN TX) = 3.3 V
   (stan recesywny).

**B. CAN z CANdle i PDS**
1. `ros2 launch pds_control rover_can.launch.py` (z ustawieniami ROS z sekcji wyżej).
2. LED2 świeci ciągle. `ros2 topic echo /stm/status`: `link_alive: true`, bez błędów TX/RX.
   `/pds/status` działa równolegle.

**C. PWM na właściwych pinach (nadal bez 24 V)**
1. `ros2 topic pub -r 20 /stm/cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.2}}"`
2. Wszystkie nSLEEP = 3.3 V. Dla każdego mostka po kolei oscyloskopem: PWM 20 kHz o wypełnieniu 20%
   (0.2 / `OPEN_LOOP_V_MAX_MPS` 1.0, osiągane rampą po ~60 ms) na **IN1**: PC8, PC6, PA0, PA8; IN2 (PC9, PC7, PA1, PA9) = 0 V.
3. `linear.x: -0.2`: PWM na **IN2**, IN1 = 0 V.
4. `angular.z: 1.0` (bez linear, wypełnienie 21%): mostki 1-2 (prawe) PWM na IN1, mostki 3-4 (lewe) na IN2.
5. Przerwij publikowanie: po 200 ms ROS wysyła X_STOP -> nSLEEP = 0 V, LED2 nadal świeci (komendy X_STOP przychodzą).
   Zatrzymaj ROS: po 500 ms LED2 wraca do krótkich błysków.

**D. Z silnikami (łazik podniesiony, koła w powietrzu)**
1. Zasilanie 24 V przez PDS, `linear.x: 0.2`. Sprawdź, które koło się kręci i w którą stronę.
2. Popraw `MOTOR_BRIDGE_OF_WHEEL_INIT` / `MOTOR_DIR_INVERT_INIT`, przebuduj, wgraj.

## Struktura

```
lazik_kola_stm32.ioc      konfiguracja CubeMX (piny, zegary, CAN, timery)
Core/                     kod generowany przez CubeMX (logika tylko w USER CODE: app_*())
App/Inc/app_config.h      wszystkie stałe
App/Src/                  czyste moduły (bez HAL, testowane na PC):
                            can_proto, kinematics, drive_ctrl, hbridge, cmd_timeout, ring_buf,
                            motor_map, status_led
                          sterowniki HAL: drv_can, drv_motor, drv_led; pętla główna: app.c
tests/                    testy hosta (make)
tools/check_pinout.py     strażnik tabeli pinów (uruchamiany przez build.sh)
build.sh, flash.sh        build (CMake + Ninja z CubeIDE 2.2.0) i wgrywanie DFU
```

### Zmiana konfiguracji CubeMX

Otwórz `lazik_kola_stm32.ioc` w STM32CubeMX (`~/STM32CubeMX/STM32CubeMX`) lub headless:

```bash
printf 'config load %s/lazik_kola_stm32.ioc\nproject generate\nexit\n' "$PWD" > /tmp/mx.txt
~/STM32CubeMX/STM32CubeMX -q /tmp/mx.txt
```

Kod w blokach `USER CODE` jest zachowywany. Po regeneracji `./build.sh` sprawdzi, czy piny nadal zgadzają się z tabelą.
Projekt można też otworzyć w STM32CubeIDE 2.x (import projektu CMake).
