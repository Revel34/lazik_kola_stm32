/** drv_led.h — STATUS_LED1 (PB11), STATUS_LED2 (PB12). */
#ifndef DRV_LED_H
#define DRV_LED_H
#include <stdbool.h>
void drv_led_set(bool led1, bool led2);
#endif
