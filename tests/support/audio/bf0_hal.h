#ifndef TEST_AUDIO_HAL_H
#define TEST_AUDIO_HAL_H

#include <stdint.h>

typedef struct { unsigned latch; } GPIO_TypeDef;
typedef unsigned GPIO_PinState;
extern GPIO_TypeDef *hwp_gpio1;
enum { PAD_PA42 = 42, GPIO_A42 = 42, PIN_PULLDOWN, PIN_MODE_INPUT, PIN_MODE_OUTPUT };
void HAL_GPIO_WritePin(GPIO_TypeDef *, uint16_t, GPIO_PinState);
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *, uint16_t);
int HAL_PIN_Set(int, int, int, int);
void rt_pin_mode(rt_base_t, rt_base_t);
void rt_pin_write(rt_base_t, rt_base_t);
int rt_pin_read(rt_base_t);

#endif
