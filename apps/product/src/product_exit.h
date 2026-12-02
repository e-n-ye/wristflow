#ifndef WRISTFLOW_PRODUCT_EXIT_H
#define WRISTFLOW_PRODUCT_EXIT_H
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    WF_EXIT_REFUSED, WF_EXIT_CHARGER, WF_EXIT_SAVE, WF_EXIT_PERIPHERALS, WF_EXIT_COMMIT
} wf_product_exit_result_t;

/* Main thread only. Prepare may wait for device workers. Trace runs before
 * masking interrupts. Commit runs with storage locked and must never block. */
wf_product_exit_result_t wf_product_exit(bool shutdown, bool radio_enabled,
    bool (*prepare)(void *), void (*trace)(void *, uint32_t), bool (*commit)(void *), void *context);
#endif
