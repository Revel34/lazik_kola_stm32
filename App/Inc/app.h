/** app.h — aplikacja płytki kół. main.c woła app_init() raz i app_loop_once() w pętli. */
#ifndef APP_H
#define APP_H

/* Na początku main() tuż po HAL_Init(): zamrożenie IWDG/timerów w debugu, odczyt przyczyny resetu. */
void app_early_init(void);
void app_init(void);
void app_loop_once(void);

#endif
