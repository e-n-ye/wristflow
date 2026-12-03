#ifndef WRISTFLOW_PRODUCT_AUDIO_H
#define WRISTFLOW_PRODUCT_AUDIO_H

#include <stdbool.h>

bool wf_product_audio_start(void);
void wf_product_audio_hold_for_exit(void);
bool wf_product_audio_exit_ready(void);
void wf_product_audio_release_exit(void);

#endif
