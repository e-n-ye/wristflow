#ifndef WRISTFLOW_PRODUCT_AUDIO_H
#define WRISTFLOW_PRODUCT_AUDIO_H

#include <stdbool.h>

bool wf_product_audio_start(void);
void wf_product_audio_hold_for_exit(void);
bool wf_product_audio_exit_ready(void);
void wf_product_audio_release_exit(void);
#ifdef WF_POWER_DIAG_PAIRED
/* One 300 ms 1 kHz beep at a PCM peak percent; false while busy or held. */
bool wf_product_audio_diag_beep(unsigned percent);
/* Forget the last beep's VBAT readout (no-op while a beep is active). */
void wf_product_audio_diag_clear(void);
/* Board VBAT before, during and after the last beep in mV (0 = unavailable). */
bool wf_product_audio_diag_vbat(unsigned millivolts[3]);
#endif

#endif
