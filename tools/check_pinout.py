#!/usr/bin/env python3
"""
check_pinout.py — strażnik pinów płytki kół (STM32G474RET3).

Porównuje WYMAGANĄ tabelę pinów PCB (~/gemini_plan/piny stm - Arkusz1.pdf, 2026-12-06,
+ schemat MCU dla LED PB11/PB12) z:
  1. lazik_kola_stm32.ioc               (konfiguracja CubeMX),
  2. wygenerowanym kodem Core/Src/*.c i Core/Inc/main.h (to, co naprawdę trafia do MCU),
  3. App/Src/motor_map.c                (tabela mostków używana przez firmware).
Dodatkowo pilnuje zegarów, timingów CAN i zakazu zapisu option bytes.

Każda rozbieżność = kod wyjścia 1 (build.sh przerywa budowanie).
Uruchom: python3 tools/check_pinout.py
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# ── Tabela wymagana (jedyne źródło prawdy dla tego skryptu) ──────────────────
# pin: (timer, kanał, AF, mostek, IN)   — w komentarzu numer nóżki LQFP64 z arkusza
PWM = {
    "PC8": ("TIM8", 3, 4, 1, "IN1"),  # nóżka 40
    "PC9": ("TIM8", 4, 4, 1, "IN2"),  # 41
    "PC6": ("TIM8", 1, 4, 2, "IN1"),  # 38
    "PC7": ("TIM8", 2, 4, 2, "IN2"),  # 39
    "PA0": ("TIM5", 1, 2, 3, "IN1"),  # 12
    "PA1": ("TIM5", 2, 2, 3, "IN2"),  # 13
    "PA8": ("TIM1", 1, 6, 4, "IN1"),  # 42
    "PA9": ("TIM1", 2, 6, 4, "IN2"),  # 43
}
# pin: etykieta GPIO (wyjście, stan początkowy LOW)
GPIO_OUT = {
    "PB9": "H1_nSLEEP",   # nóżka 62
    "PB1": "H2_nSLEEP",   # 25
    "PB0": "H3_nSLEEP",   # 24
    "PB2": "H4_nSLEEP",   # 26
    "PB11": "STATUS_LED1",
    "PB12": "STATUS_LED2",
}
CAN = {"PB5": "FDCAN2_RX", "PB6": "FDCAN2_TX"}  # nóżki 58 / 59
OTHER = {
    "PA13": "SYS_JTMS-SWDIO",
    "PA14": "SYS_JTCK-SWCLK",
}
# Piny, których firmware NIE może konfigurować (BOOT0, USB, linie DRV diag, sieci z innych arkuszy)
# PF0/PF1: kwarc — nie konfigurowane jako GPIO; HSE włącza w razie powodzenia App/Src/app_clock.c
FORBIDDEN = ["PF0-OSC_IN", "PF1-OSC_OUT", "PB8-BOOT0", "PB8", "PA11", "PA12", "PA10", "PA15", "PB7", "PC10", "PC4",
             "PC3", "PA5", "PA7", "PA2", "PA3", "PA4", "PC1", "PC14-OSC32_IN", "PC15-OSC32_OUT",
             "PC0", "PC13", "PC2"]

errors = []


def err(msg):
    errors.append(msg)


def read(rel):
    p = ROOT / rel
    if not p.exists():
        err(f"brak pliku {rel}")
        return ""
    return p.read_text(encoding="utf-8", errors="replace")


def gpio_pin_mask(pin):  # "PC8" -> ("GPIOC", "GPIO_PIN_8")
    return f"GPIO{pin[1]}", f"GPIO_PIN_{int(pin[2:])}"


# ── 1. .ioc ──────────────────────────────────────────────────────────────────
ioc = {}
for line in read("lazik_kola_stm32.ioc").splitlines():
    if "=" in line and not line.startswith("#"):
        k, v = line.split("=", 1)
        ioc[k.replace("\\ ", " ")] = v

if ioc.get("Mcu.UserName") != "STM32G474RETx" or ioc.get("Mcu.Package") != "LQFP64":
    err(f".ioc: zły MCU {ioc.get('Mcu.UserName')} / {ioc.get('Mcu.Package')}")

configured = {ioc[k] for k in ioc if re.fullmatch(r"Mcu\.Pin\d+", k)}
allowed = set(PWM) | set(GPIO_OUT) | set(CAN) | set(OTHER)
for p in sorted(configured):
    if p.startswith("VP_"):
        continue
    if p not in allowed:
        err(f".ioc: pin {p} jest skonfigurowany, a nie ma go w tabeli")
for p in FORBIDDEN:
    if p in configured or f"{p}.Signal" in ioc:
        err(f".ioc: pin {p} nie może być konfigurowany")

for pin, (tim, ch, _af, br, inx) in PWM.items():
    sig = f"S_{tim}_CH{ch}"
    if ioc.get(f"{pin}.Signal") != sig:
        err(f".ioc: {pin} ({br}. mostek {inx}) ma sygnał {ioc.get(f'{pin}.Signal')}, oczekiwano {sig}")
    sh = ioc.get(f"SH.{sig}.0", "")
    if not sh.startswith(f"{tim}_CH{ch},PWM Generation{ch} CH{ch}"):
        err(f".ioc: {sig} nie jest w trybie PWM Generation (jest: '{sh}')")
    if ioc.get(f"{tim}.Channel-PWM Generation{ch} CH{ch}") != f"TIM_CHANNEL_{ch}":
        err(f".ioc: {tim} kanał {ch} nie jest skonfigurowany jako PWM")

for tim in ("TIM1", "TIM5", "TIM8"):
    if ioc.get(f"{tim}.Prescaler") != "0" or ioc.get(f"{tim}.PeriodNoDither") != "7999":
        err(f".ioc: {tim} musi mieć PSC=0, ARR=7999 (20 kHz przy 160 MHz)")
    if ioc.get(f"{tim}.AutoReloadPreload") != "TIM_AUTORELOAD_PRELOAD_ENABLE":
        err(f".ioc: {tim} bez ARPE")

for pin, label in GPIO_OUT.items():
    if ioc.get(f"{pin}.Signal") != "GPIO_Output":
        err(f".ioc: {pin} ({label}) nie jest GPIO_Output")
    if ioc.get(f"{pin}.GPIO_Label") != label:
        err(f".ioc: {pin} ma etykietę {ioc.get(f'{pin}.GPIO_Label')}, oczekiwano {label}")
    if ioc.get(f"{pin}.PinState", "GPIO_PIN_RESET") != "GPIO_PIN_RESET":
        err(f".ioc: {pin} musi startować w stanie LOW")

for pin, sig in {**CAN, **OTHER}.items():
    if ioc.get(f"{pin}.Signal") != sig:
        err(f".ioc: {pin} ma sygnał {ioc.get(f'{pin}.Signal')}, oczekiwano {sig}")

expect_rcc = {
    "RCC.HSE_VALUE": "16000000", "RCC.PLLSourceVirtual": "RCC_PLLSOURCE_HSI",
    "RCC.PLLM": "RCC_PLLM_DIV2", "RCC.PLLN": "40", "RCC.PLLR": "RCC_PLLR_DIV2",
    "RCC.PLLQ": "RCC_PLLQ_DIV4", "RCC.SYSCLKFreq_VALUE": "160000000",
    "RCC.FDCANFreq_Value": "80000000", "RCC.FDCANCLockSelection": "RCC_FDCANCLKSOURCE_PLL",
}
for k, v in expect_rcc.items():
    if ioc.get(k) != v:
        err(f".ioc: {k} = {ioc.get(k)}, oczekiwano {v}")

# ── 2. Wygenerowany kod ──────────────────────────────────────────────────────
tim_c = read("Core/Src/tim.c")
post = tim_c[tim_c.find("void HAL_TIM_MspPostInit"):]
for tim in ("TIM1", "TIM5", "TIM8"):
    m = re.search(rf"Instance=={tim}\)(.*?)(?:else if|\n}}\n)", post, re.S)
    block = m.group(1) if m else ""
    pins = [p for p, d in PWM.items() if d[0] == tim]
    for p in pins:
        port, mask = gpio_pin_mask(p)
        af = PWM[p][2]
        if mask not in block or f"HAL_GPIO_Init({port}" not in block:
            err(f"tim.c: {p} nie jest inicjalizowany dla {tim}")
        if f"GPIO_AF{af}_{tim}" not in block:
            err(f"tim.c: brak GPIO_AF{af}_{tim} dla {tim}")
    m = re.search(rf"htim{tim[3:]}\.Init\.Prescaler = (\d+);.*?htim{tim[3:]}\.Init\.Period = (\d+);", tim_c, re.S)
    if not m or m.groups() != ("0", "7999"):
        err(f"tim.c: {tim} PSC/ARR inne niż 0/7999")
    for p, d in PWM.items():
        if d[0] == tim and f"HAL_TIM_PWM_ConfigChannel(&htim{tim[3:]}, &sConfigOC, TIM_CHANNEL_{d[1]})" not in tim_c:
            err(f"tim.c: brak konfiguracji PWM {tim} CH{d[1]} ({p})")

fdcan_c = read("Core/Src/fdcan.c")
for pin, sig in CAN.items():
    _, mask = gpio_pin_mask(pin)
    if mask not in fdcan_c:
        err(f"fdcan.c: {pin} ({sig}) nie jest inicjalizowany")
if "GPIO_AF9_FDCAN2" not in fdcan_c or "HAL_GPIO_Init(GPIOB" not in fdcan_c:
    err("fdcan.c: FDCAN2 musi być na GPIOB z AF9")
if "hfdcan2.Instance = FDCAN2;" not in fdcan_c:
    err("fdcan.c: brak instancji FDCAN2")
for k, v in {"NominalPrescaler": 1, "NominalTimeSeg1": 63, "NominalTimeSeg2": 16, "NominalSyncJumpWidth": 16,
             "DataPrescaler": 2, "DataTimeSeg1": 31, "DataTimeSeg2": 8, "DataSyncJumpWidth": 8}.items():
    if f"hfdcan2.Init.{k} = {v};" not in fdcan_c:
        err(f"fdcan.c: {k} != {v} (1 Mbit/s nominal/data przy 80 MHz)")
if "FdcanClockSelection = RCC_FDCANCLKSOURCE_PLL" not in fdcan_c:
    err("fdcan.c: zegar FDCAN musi być z PLLQ (80 MHz)")

main_h = read("Core/Inc/main.h")
for pin, label in GPIO_OUT.items():
    port, mask = gpio_pin_mask(pin)
    if f"#define {label}_Pin {mask}" not in main_h or f"#define {label}_GPIO_Port {port}" not in main_h:
        err(f"main.h: {label} nie wskazuje na {pin}")

main_c = read("Core/Src/main.c")
for frag in ("RCC_OscInitStruct.HSIState = RCC_HSI_ON;", "RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;",
             "RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV2;", "RCC_OscInitStruct.PLL.PLLN = 40;",
             "RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV4;", "RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;",
             "app_early_init();", "app_clock_try_hse();", "app_init();", "app_loop_once();"):
    if frag not in main_c:
        err(f"main.c: brak '{frag}'")
i_sys = main_c.find("  SystemClock_Config();")
i_try = main_c.find("app_clock_try_hse();")
i_can = main_c.find("  MX_FDCAN2_Init();")
if not (0 <= i_sys < i_try < i_can):
    err("main.c: app_clock_try_hse() musi być po SystemClock_Config() i przed MX_FDCAN2_Init()")
clk_c = read("App/Src/app_clock.c")
for frag in ("RCC_PLLSOURCE_HSE", "RCC_PLLSOURCE_HSI", "PLLM = RCC_PLLM_DIV2", "PLLN = 40",
             "PLLQ = RCC_PLLQ_DIV4", "PLLR = RCC_PLLR_DIV2", "RCC_HSE_ON"):
    if frag not in clk_c:
        err(f"app_clock.c: brak '{frag}' (PLL z HSE/HSI musi dawać 160 MHz / FDCAN 80 MHz)")
if "HAL_PWREx_DisableUCPDDeadBattery();" not in read("Core/Src/stm32g4xx_hal_msp.c"):
    err("stm32g4xx_hal_msp.c: brak HAL_PWREx_DisableUCPDDeadBattery() (PB6 = CAN TX!)")

gpio_c = read("Core/Src/gpio.c")
if "GPIO_PIN_8" in gpio_c:
    err("gpio.c: PB8/BOOT0 nie może być konfigurowany")

# ── 3. motor_map.c zgodny z tabelą ──────────────────────────────────────────
mm = read("App/Src/motor_map.c")
rows = re.findall(r'\{\s*"(\d)\. hbridge",\s*\{\s*PWM_(TIM\d),\s*(\d),\s*"(P\w+)"\s*\},'
                  r'\s*\{\s*PWM_(TIM\d),\s*(\d),\s*"(P\w+)"\s*\},\s*"(P\w+)"\s*\}', mm)
if len(rows) != 4:
    err(f"motor_map.c: oczekiwano 4 mostków, znaleziono {len(rows)}")
nsleep_of = {1: "PB9", 2: "PB1", 3: "PB0", 4: "PB2"}
for br, t1, c1, p1, t2, c2, p2, ns in rows:
    br = int(br)
    for t, c, p, inx in ((t1, c1, p1, "IN1"), (t2, c2, p2, "IN2")):
        exp = PWM.get(p)
        if not exp or exp[0] != t or exp[1] != int(c) or exp[3] != br or exp[4] != inx:
            err(f"motor_map.c: mostek {br} {inx} = {t} CH{c} {p} niezgodne z tabelą")
    if nsleep_of.get(br) != ns:
        err(f"motor_map.c: mostek {br} nSLEEP = {ns}, oczekiwano {nsleep_of.get(br)}")

# ── 4. Zakazy ────────────────────────────────────────────────────────────────
for p in list((ROOT / "App").rglob("*.[ch]")) + list((ROOT / "Core").rglob("*.[ch]")):
    t = p.read_text(encoding="utf-8", errors="replace")
    if re.search(r"HAL_FLASHEx_OBProgram|HAL_FLASH_OB_Unlock|OB_USER_nSWBOOT0", t):
        err(f"{p.relative_to(ROOT)}: zapis option bytes jest zabroniony (wgrywanie tylko przez DFU/BOOT0)")

if errors:
    print("check_pinout: BŁĘDY (%d):" % len(errors))
    for e in errors:
        print("  - " + e)
    sys.exit(1)
print("check_pinout: OK (8 kanałów PWM, 4x nSLEEP, 2x LED, FDCAN2 PB5/PB6, PLL 160 MHz z HSI (próba HSE 16 MHz), FDCAN 80 MHz)")
