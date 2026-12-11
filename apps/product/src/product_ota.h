#ifndef WF_PRODUCT_OTA_H
#define WF_PRODUCT_OTA_H
#include "ui_shell.h"
#ifdef WF_OTA_PRODUCT
bool wf_product_ota_boot_transition(void);
void wf_product_ota_identify(wristflow_ui_shell_t *shell);
void wf_product_ota_start(wristflow_ui_shell_t *shell, bool services_started);
void wf_product_ota_present(wristflow_ui_shell_t *shell);
void wf_product_ota_poll(wristflow_ui_shell_t *shell, bool display_active);
bool wf_product_ota_trial_pending(void);
bool wf_product_ota_exit_busy(void);
#else
static inline bool wf_product_ota_boot_transition(void) { return false; }
static inline void wf_product_ota_identify(wristflow_ui_shell_t *shell) {(void)shell;}
static inline void wf_product_ota_start(wristflow_ui_shell_t *shell, bool started) {(void)shell;(void)started;}
static inline void wf_product_ota_present(wristflow_ui_shell_t *shell) {(void)shell;}
static inline void wf_product_ota_poll(wristflow_ui_shell_t *shell, bool display_active)
{
    (void)shell;
    (void)display_active;
}
static inline bool wf_product_ota_trial_pending(void) {return false;}
static inline bool wf_product_ota_exit_busy(void) {return false;}
#endif
#endif
