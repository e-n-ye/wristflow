#include "rtthread.h"
#define RT_NULL NULL
#define PIN_MODE_INPUT 0
#define PIN_IRQ_MODE_RISING_FALLING 3
#define PIN_HIGH 1
void rt_pin_mode(int, int);
int rt_pin_read(int);
int rt_pin_attach_irq(int, unsigned, void (*)(void *), void *);
int rt_pin_detach_irq(int);
int rt_pin_irq_enable(int, unsigned);
