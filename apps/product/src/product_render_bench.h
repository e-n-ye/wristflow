#ifndef WF_PRODUCT_RENDER_BENCH_H
#define WF_PRODUCT_RENDER_BENCH_H

#include "ui_shell.h"

/* UI thread only. FinSH submits a scenario and exports the completed RAM capture. */
bool wf_render_bench_poll(wristflow_ui_shell_t *shell, bool eligible);
void wf_render_bench_timer_elapsed(uint32_t elapsed_ms);
void wf_render_bench_interrupt(void);

#endif
