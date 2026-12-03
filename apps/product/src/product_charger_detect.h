#ifndef WRISTFLOW_PRODUCT_CHARGER_DETECT_H
#define WRISTFLOW_PRODUCT_CHARGER_DETECT_H
#include <stdbool.h>
/* The callback signals the charger worker from the board IRQ. */
bool wristflow_product_charger_detect_start(void (*changed)(void));
void wristflow_product_charger_detect_stop(void);
#endif
