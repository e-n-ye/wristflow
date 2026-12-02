#ifndef WRISTFLOW_PRODUCT_EXIT_H
#define WRISTFLOW_PRODUCT_EXIT_H
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    WF_EXIT_REFUSED, WF_EXIT_CHARGER, WF_EXIT_SAVE, WF_EXIT_PERIPHERALS, WF_EXIT_COMMIT
} wf_product_exit_result_t;

/* Main thread only. Prepare may wait for device workers. Commit runs after
 * storage is locked and interrupts are masked; it must never block. */
wf_product_exit_result_t wf_product_exit(bool shutdown, bool radio_enabled,
    bool (*prepare)(void *), bool (*commit)(void *, uint32_t), void *context);
#endif
