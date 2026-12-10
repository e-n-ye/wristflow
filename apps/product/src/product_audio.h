#ifndef WRISTFLOW_PRODUCT_AUDIO_H
#define WRISTFLOW_PRODUCT_AUDIO_H

#include <stdbool.h>
#include <stdint.h>

bool wf_product_audio_start(void);
/* One 300 ms startup beep at 50% PCM peak, through the normal audio worker. */
bool wf_product_audio_boot_tone(void);
void wf_product_audio_hold_for_exit(void);
bool wf_product_audio_exit_ready(void);
void wf_product_audio_release_exit(void);
/* Alarm/countdown tone: a fixed 50% 300 ms beep every second for up to
 * 30 s. Returns a nonzero session id, or 0 when audio is unavailable. */
uint32_t wf_product_audio_reminder_start(void);
/* Ends that session and mutes a beep it is playing; stale ids are ignored. */
void wf_product_audio_reminder_stop(uint32_t id);
#ifdef WF_POWER_DIAG_PAIRED
/* One 300 ms 1 kHz beep at a PCM peak percent; false while busy or held. */
bool wf_product_audio_diag_beep(unsigned percent);
/* Forget the last beep's VBAT readout (no-op while a beep is active). */
void wf_product_audio_diag_clear(void);
/* Board VBAT before, during and after the last beep in mV (0 = unavailable). */
bool wf_product_audio_diag_vbat(unsigned millivolts[3]);
#endif

#endif
