#ifndef WRISTFLOW_PRODUCT_HIBERNATE_H
#define WRISTFLOW_PRODUCT_HIBERNATE_H
#include <stdbool.h>
#include <stdint.h>

bool wf_product_hibernate_boot(bool *key);
void wf_product_hibernate_trace(void *context, uint32_t generation);
/* Called with interrupts masked and with the board peripherals quiesced. */
bool wf_product_hibernate_enter(void *context);
bool wf_product_touch_off(void);
void wf_product_touch_off_begin(void);
#ifdef WF_POWER_DIAG_PAIRED
/* Diagnostic: keep every pad's last state through Hibernate (PMUC PIN_RET). */
void wf_product_hibernate_retain_pins(bool retain);
#endif
#endif
