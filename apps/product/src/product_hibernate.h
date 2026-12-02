#ifndef WRISTFLOW_PRODUCT_HIBERNATE_H
#define WRISTFLOW_PRODUCT_HIBERNATE_H
#include <stdbool.h>
#include <stdint.h>

bool wf_product_hibernate_boot(bool *key);
/* Called with interrupts masked and with the board peripherals quiesced. */
bool wf_product_hibernate_enter(void *context, uint32_t generation);
bool wf_product_touch_off(void);
void wf_product_touch_off_begin(void);
#endif
