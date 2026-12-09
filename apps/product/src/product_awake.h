#ifndef WRISTFLOW_PRODUCT_AWAKE_H
#define WRISTFLOW_PRODUCT_AWAKE_H

#include <stdbool.h>

struct wristflow_ui_shell;

/* UI thread only. A successful start may need to wait for the first lit frame. */
bool wf_product_awake_apply(struct wristflow_ui_shell *shell, bool eligible, bool screen_off);
void wf_product_awake_screen_on(void);

/* Background services may skip routine console diagnostics during a UART hold. */
bool wf_product_awake_active(void);

#endif
