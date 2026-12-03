#include "product_exit.h"
#include <rtthread.h>
#include <rthw.h>
#include "product_alarm.h"
#include "product_audio.h"
#include "product_ble.h"
#include "product_charger.h"
#include "product_flash_gate.h"
#include "product_runtime_record.h"
#include "product_services.h"
#include "product_settings_store.h"
#include "product_steps.h"
#include "product_storage_access.h"

static bool record_saved(uint32_t generation)
{
    wf_runtime_summary_t current, durable;
    bool valid, pending;
    return wf_product_runtime_status(&current, &durable, &valid, &pending) &&
        valid && !pending && current.boot == durable.boot && durable.generation == generation;
}

static bool try_commit(void (*trace)(void *, uint32_t), bool (*commit)(void *),
    void *context, uint32_t generation)
{
    bool attempted = false;
    if (!wristflow_product_alarm_hold_saved()) return false;
    if (wf_product_storage_gate_acquire(100)) {
        if (!wristflow_product_services_storage_failed() && wf_product_flash_gate_take()) {
            if (trace && wf_product_steps_held() && wf_product_charger_inhibited())
                trace(context, generation);
            rt_base_t level = rt_hw_interrupt_disable();
            if (wf_product_steps_held() && wf_product_charger_inhibited())
                attempted = commit(context);
            rt_hw_interrupt_enable(level);
            wf_product_flash_gate_give();
        }
        wf_product_storage_gate_release();
    }
    wristflow_product_alarm_release();
    return attempted;
}

wf_product_exit_result_t wf_product_exit(bool shutdown, bool radio_enabled,
    bool (*prepare)(void *), void (*trace)(void *, uint32_t), bool (*commit)(void *), void *context)
{
    wf_product_audio_hold_for_exit();
    bool charger = shutdown && wf_product_charger_hold(true);
    if (shutdown && !charger) {
        wf_product_audio_release_exit();
        return WF_EXIT_CHARGER;
    }
    bool settings = wristflow_product_settings_hold();
    uint32_t generation;
    bool record = settings && wf_product_runtime_hold(&generation);
    bool steps = record && wf_product_steps_hold(shutdown);
    if (!shutdown && steps) charger = wf_product_charger_hold(false);
    wf_product_exit_result_t result = WF_EXIT_SAVE;
    if (steps && charger) {
        bool prepared = false;
        wristflow_product_ble_enable(false);
        rt_tick_t started = rt_tick_get();
        while (rt_tick_get() - started < rt_tick_from_millisecond(14000)) {
            wristflow_save_state_t config = wristflow_product_settings_drain();
            if (config == WRISTFLOW_SAVE_FAILED || wf_product_runtime_failed() ||
                wristflow_product_services_storage_failed()) break;
            wf_radio_policy_t radio = wristflow_product_ble_radio();
            if (config == WRISTFLOW_SAVE_DONE && record_saved(generation) &&
                wf_radio_suspended(&radio) && wf_product_steps_held() && wf_product_charger_inhibited()) {
                if (!wf_product_audio_exit_ready()) {
                    result = WF_EXIT_PERIPHERALS;
                    rt_thread_mdelay(50);
                    continue;
                }
                if (!prepared && prepare && !prepare(context)) {
                    result = WF_EXIT_PERIPHERALS;
                    break;
                }
                prepared = true;
                result = WF_EXIT_COMMIT;
                if (try_commit(trace, commit, context, generation)) break;
            }
            rt_thread_mdelay(50);
        }
        wristflow_product_ble_enable(radio_enabled);
    }
    if (shutdown && wf_product_charger_shutdown_unknown()) result = WF_EXIT_CHARGER;
    if (steps) wf_product_steps_resume();
    if (record) wf_product_runtime_resume();
    if (settings) wristflow_product_settings_resume();
    if (charger) wf_product_charger_release();
    wf_product_audio_release_exit();
    return result;
}
