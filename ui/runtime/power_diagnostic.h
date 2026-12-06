#ifndef WRISTFLOW_POWER_DIAGNOSTIC_H
#define WRISTFLOW_POWER_DIAGNOSTIC_H
#include <stdbool.h>

typedef enum {
    WF_POWER_BASELINE,
    WF_POWER_MAG_STANDBY,
    WF_POWER_LIGHT_STANDBY,
    WF_POWER_IMU_FIFO,
    WF_POWER_FAST_SLOW,
    WF_POWER_AOD_NORMAL,
    WF_POWER_AOD_HOST_SLEEP,
    WF_POWER_FPS_OFF,
    WF_POWER_MODE_COUNT
} wf_power_mode_t;

typedef enum { WF_POWER_APPLIED, WF_POWER_APPLYING, WF_POWER_FAILED } wf_power_apply_t;

bool wf_power_select(wf_power_mode_t mode);
wf_power_mode_t wf_power_mode(void);
const char *wf_power_result(void);
bool wf_power_adv_select(bool enable);
bool wf_power_sensor_select(wf_power_mode_t mode);
wf_power_apply_t wf_power_sensor_status(void);
unsigned wf_power_sensor_fifo_words(void);
#endif
