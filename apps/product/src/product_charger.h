#ifndef WRISTFLOW_PRODUCT_CHARGER_H
#define WRISTFLOW_PRODUCT_CHARGER_H
#include <stdbool.h>
#include "power_state.h"

void wristflow_product_charger_report(void);
/* Startup only; early board hook inhibits, worker then owns automatic USB cycles. */
bool wristflow_product_charger_service_start(bool usb_wake);
bool wf_product_charger_hold(bool shutdown);
bool wf_product_charger_inhibited(void);
bool wf_product_charger_shutdown_unknown(void);
void wf_product_charger_release(void);
/* Cached display fields only: no I/O or charging control from UI. */
void wristflow_product_charger_display(wristflow_power_snapshot_t *power);

#endif
