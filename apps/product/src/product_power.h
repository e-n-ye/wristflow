#ifndef WRISTFLOW_PRODUCT_POWER_H
#define WRISTFLOW_PRODUCT_POWER_H

#include "power_state.h"

/* Bounded device I/O for workers and explicit OTA handoff. Publish voltage before PG
 * so a slow I2C observation cannot delay the independent ADC result. */
bool wristflow_product_power_adc_init(void); /* Startup only, before either worker. */
wristflow_power_snapshot_t wristflow_product_power_voltage(void);
void wristflow_product_power_input(wristflow_power_snapshot_t *sample);

/* UI-facing operations only enqueue/copy. No device access or waiting. */
bool wristflow_product_power_start(void);
void wristflow_product_power_screen(bool lit);
/* AOD only permits explicit coalesced requests; it creates no sampling timer. */
void wristflow_product_power_aod(bool active);
void wristflow_product_power_request(void);
#ifdef WF_CYCLE_LOG
/* Dedicated experiment only: permits OFF acquisition and holds MCU IDLE.
 * The cycle worker owns the bounded session and five-second request cadence. */
void wristflow_product_power_experiment(bool active);
#endif
wristflow_power_snapshot_t wristflow_product_power_snapshot(void);

#endif
