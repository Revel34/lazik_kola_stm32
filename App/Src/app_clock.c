#include "app_clock.h"
#include "app_config.h"
#include "main.h"

static bool s_hse;

/* PLL: M=/2, N=x40 (VCO 320 MHz), P=/2, Q=/4 (FDCAN 80 MHz), R=/2 (SYSCLK 160 MHz) z podanego źródła. */
static HAL_StatusTypeDef pll_from(uint32_t source)
{
    RCC_OscInitTypeDef osc = {0};
    osc.OscillatorType = RCC_OSCILLATORTYPE_NONE;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = source;
    osc.PLL.PLLM = RCC_PLLM_DIV2;
    osc.PLL.PLLN = 40;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    osc.PLL.PLLQ = RCC_PLLQ_DIV4;
    osc.PLL.PLLR = RCC_PLLR_DIV2;
    return HAL_RCC_OscConfig(&osc);
}

static HAL_StatusTypeDef sysclk_from(uint32_t source)
{
    RCC_ClkInitTypeDef clk = {0};
    clk.ClockType = RCC_CLOCKTYPE_SYSCLK;
    clk.SYSCLKSource = source;
    return HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_4);
}

void app_clock_try_hse(void)
{
    s_hse = false;
#if CLOCK_TRY_HSE
    /* PLL nie może być przestawiany, gdy taktuje rdzeń: chwilowo SYSCLK = HSI 16 MHz. */
    if (sysclk_from(RCC_SYSCLKSOURCE_HSI) != HAL_OK) {
        return;     /* zostajemy na PLL z HSI (ustawionym przez SystemClock_Config) */
    }

    RCC_OscInitTypeDef osc = {0};
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;              /* czeka maks. HSE_STARTUP_TIMEOUT (100 ms) */
    if (HAL_RCC_OscConfig(&osc) == HAL_OK && pll_from(RCC_PLLSOURCE_HSE) == HAL_OK) {
        s_hse = true;
    } else {
        osc.HSEState = RCC_HSE_OFF;
        (void)HAL_RCC_OscConfig(&osc);
        if (pll_from(RCC_PLLSOURCE_HSI) != HAL_OK) {
            Error_Handler();
        }
    }

    /* Z powrotem na PLL 160 MHz (HAL robi przejście przez AHB /2 dla > 80 MHz). */
    if (sysclk_from(RCC_SYSCLKSOURCE_PLLCLK) != HAL_OK) {
        Error_Handler();
    }
#endif
}

bool app_clock_is_hse(void)
{
    return s_hse;
}
