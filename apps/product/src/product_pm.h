#ifndef WRISTFLOW_PRODUCT_PM_H
#define WRISTFLOW_PRODUCT_PM_H
#include <stdbool.h>
#include <rtthread.h>
#include "aod_display.h"

#define WF_EVENT_KEY       1u
#define WF_EVENT_PHONE     2u
#define WF_EVENT_PM_SAMPLE 4u
#define WF_EVENT_TEST_WAKE 8u
#define WF_EVENT_COUNTDOWN 16u
#define WF_EVENT_ALARM     32u
#define WF_EVENT_CHARGER   64u
#define WF_EVENT_WRIST     128u
#define WF_EVENT_KEY_STATE 256u
#define WF_EVENT_RADIO     512u
#define WF_EVENT_AOD_PROBE 1024u
#define WF_EVENT_TIME      2048u
#define WF_EVENT_POWER     4096u
#define WF_EVENT_LAB_AWAKE 8192u
#define WF_EVENT_ALL       16383u

void wristflow_product_pm_start(void);
void wristflow_product_event_send(rt_uint32_t events);
rt_uint32_t wristflow_product_event_wait(rt_int32_t timeout);
/* The UI thread regains its IDLE guard before this wait returns. */
rt_uint32_t wristflow_product_pm_aod_wait(rt_int32_t timeout, const wf_aod_display_t *aod, bool allow_light);
void wristflow_product_pm_screen(bool off);
#ifdef WF_POWER_DIAG_PAIRED
rt_tick_t wristflow_product_pm_aod_light_ticks(bool reset);
#endif
#if defined(RT_USING_PM) && defined(WF_DEV_USB_UART)
void wristflow_product_pm_usb_uart(bool vbus_present);
#endif
void wristflow_product_pm_phone_event(void);
void wristflow_product_pm_background(void);
void wristflow_product_pm_report(void);
#endif
