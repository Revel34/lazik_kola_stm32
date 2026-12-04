#include "drv_led.h"
#include "app_config.h"
#include "main.h"

static GPIO_PinState level(bool on)
{
    return (on == (LED_ACTIVE_HIGH != 0)) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

void drv_led_set(bool led1, bool led2)
{
    HAL_GPIO_WritePin(STATUS_LED1_GPIO_Port, STATUS_LED1_Pin, level(led1));
    HAL_GPIO_WritePin(STATUS_LED2_GPIO_Port, STATUS_LED2_Pin, level(led2));
}
