#ifdef WF_OTA_PRODUCT
#include <rtthread.h>
#include <rthw.h>
#include <rtdevice.h>
#include <bf0_hal.h>
#include <drv_flash.h>
#include <drv_lcd.h>
#include <ptab.h>
#include <string.h>
#include "ota_trial.h"
#include "product_ble.h"
#include "product_exit.h"
#include "product_pm.h"
#include "product_ota.h"
#include "product_ota_view.h"
#include "product_runtime_record.h"
#include "product_services.h"
#include "product_settings_store.h"
#include "product_power.h"
#include "wristflow_ui.h"

enum { SLOT_BYTES = HCPU_FLASH_CODE_SIZE / 2, HEADER_BYTES = 336 };
_Static_assert(HCPU_FLASH_CODE_START_ADDR == 0x12020000 && SLOT_BYTES == 0x400000, "Product slot layout");
_Static_assert(KVDB_DFU_REGION_SIZE == 16384, "Two independent journal units required");
static const char board[24] = "sf32lb52-lchspi-ulp";
static uint32_t trial, version, outcome;
static unsigned running;
static bool services_ready, attempted;
enum ota_request { OTA_IDLE, OTA_RECEIVER, OTA_USB };
static enum ota_request requested;
static uint32_t request_token;
static rt_tick_t first_frame;
static rt_device_t display;
static char trial_awake;

/* All selection and writes to the journal belong to RAM boot or the receiver.
 * Here a mapped Product checks its boot context before it can request a reset. */
static bool inspect(void)
{
    if (hwp_mpi2->CR & MPI_CR_CTRE) return false;
    if (!hwp_mpi2->AASAR && !hwp_mpi2->AAEAR && !hwp_mpi2->AAOAR) running = 0;
    else if (hwp_mpi2->AASAR == HCPU_FLASH_CODE_OFFSET && hwp_mpi2->AAEAR == HCPU_FLASH_CODE_OFFSET + SLOT_BYTES &&
             hwp_mpi2->AAOAR == SLOT_BYTES) running = 1;
    else return false;
    uint8_t raw[2][WF_OTA_AB_BYTES];
    for (unsigned i = 0; i < 2; i++) {
        uint32_t addr = KVDB_DFU_REGION_START_ADDR + i * (KVDB_DFU_REGION_SIZE / 2);
        if (rt_flash_read(addr, raw[i], sizeof raw[i]) != sizeof raw[i]) return false;
    }
    wf_ota_ab_state_t state;
    int selected = wf_ota_ab_select(&state, raw[0], sizeof raw[0], raw[1], sizeof raw[1]);
    if (selected < 0) return false;
    uint32_t word = HAL_Get_backup(RTC_BAKCUP_OTA_FORCE_MODE);
    bool trying = state.phase == WF_OTA_AB_TRIED && state.pending == running &&
                  word == (WF_OTA_TRIAL_PENDING | wf_ota_trial_cookie(&state)) &&
                  (hwp_wdt1->WDT_SR & WDT_WDT_SR_WDT_ACTIVE);
    if (!trying && (state.phase != WF_OTA_AB_STABLE || state.stable != running || word != 0)) return false;
    uint32_t manifest[20];
    memcpy(manifest, (const void *)(HCPU_FLASH_CODE_START_ADDR + SLOT_BYTES - HEADER_BYTES), sizeof manifest);
    const wf_ota_ab_image_t *image = &state.image[running];
    if (memcmp(manifest, "WFR1", 4) || manifest[1] != 1 || memcmp(manifest + 2, board, sizeof board) ||
        manifest[8] != 1 || manifest[9] != HCPU_FLASH_CODE_START_ADDR ||
        manifest[10] != image->bytes || manifest[11] != image->release ||
        memcmp(manifest + 12, image->sha256, sizeof image->sha256)) return false;
    trial = trying ? word : 0;
    version = image->release;
    uint32_t receipt = HAL_Get_backup(RTC_BACKUP_NAND_OTA_DES);
    uint32_t kind = receipt & WF_OTA_TRIAL_KIND;
    if (kind == WF_OTA_RESULT_SUCCESS || kind == WF_OTA_RESULT_ROLLBACK) {
        HAL_Set_backup(RTC_BACKUP_NAND_OTA_DES, 0);
        wf_ota_ab_state_t previous;
        if (HAL_Get_backup(RTC_BACKUP_NAND_OTA_DES) == 0 &&
            wf_ota_ab_decode(&previous, raw[1 - selected], sizeof raw[0]))
            outcome = wf_ota_trial_result(receipt, &state, &previous);
    }
    return true;
}

static bool queue_request(enum ota_request kind, uint32_t token)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool accepted = services_ready && version && !trial && requested == OTA_IDLE;
    if (accepted) {
        request_token = token;
        requested = kind;
    }
    rt_hw_interrupt_enable(level);
    return accepted;
}

static bool request(void) { return queue_request(OTA_RECEIVER, 0); }

bool wf_product_ota_boot_transition(void)
{
    uint32_t word = HAL_Get_backup(RTC_BAKCUP_OTA_FORCE_MODE);
    uint32_t receipt = HAL_Get_backup(RTC_BACKUP_NAND_OTA_DES) & WF_OTA_TRIAL_KIND;
    return (word & WF_OTA_TRIAL_KIND) == WF_OTA_TRIAL_PENDING ||
        receipt == WF_OTA_RESULT_SUCCESS || receipt == WF_OTA_RESULT_ROLLBACK;
}

void wf_product_ota_identify(wristflow_ui_shell_t *shell)
{
    if (inspect()) wristflow_ui_shell_bind_firmware(shell, version, NULL);
}

void wf_product_ota_start(wristflow_ui_shell_t *shell, bool services_started)
{
    if (!version) return;
    rt_kprintf("[ota-product] slot=%c release=%u trial=%u services=%u\n", 'A'+running, version, !!trial, services_started);
    if (!services_started) { attempted = true; return; }
    services_ready = true;
    wristflow_ui_shell_bind_firmware(shell, version, trial ? NULL : request);
}

static void trial_awake_expired(void *owner) { (void)owner; }

void wf_product_ota_present(wristflow_ui_shell_t *shell)
{
    if (!services_ready) return;
    if (outcome) {
        wf_ota_notice_t kind = outcome == WF_OTA_RESULT_SUCCESS ? WF_OTA_NOTICE_SUCCESS : WF_OTA_NOTICE_ROLLBACK;
        lv_obj_t *notice = wf_product_ota_notice_create(lv_layer_top(), kind, version);
        if (notice) lv_obj_delete_delayed(notice, 6500);
    }
    if (trial) {
#ifdef WF_OTA_ROLLBACK_TEST
        rt_kprintf("[ota-product] rollback-test withholding healthy receipt\n");
        attempted = true;
        return;
#endif
        display = rt_device_find("lcd");
        /* Keep the finishing frame visible through the settle and save waits.
         * The boot watchdog still owns the trial deadline. */
        (void)wristflow_ui_shell_acquire_awake(shell, &trial_awake, "OTA trial", 45000, trial_awake_expired);
        wf_product_ota_notice_create(lv_layer_top(), WF_OTA_NOTICE_FINISHING, 0);
        lv_refr_now(NULL);
        first_frame = rt_tick_get();
    }
}
bool wf_product_ota_trial_pending(void) { return trial != 0; }
bool wf_product_ota_exit_busy(void) { return trial || requested; }

typedef struct {
    uint32_t word;
    rt_device_t lcd;
    uint8_t original;
    bool dimmed;
} reboot_handoff_t;

static bool prepare_reboot_display(void *context)
{
    reboot_handoff_t *handoff = context;
    if (!handoff->lcd || handoff->dimmed ||
        rt_device_control(handoff->lcd, RTGRAPHIC_CTRL_GET_BRIGHTNESS, &handoff->original) != RT_EOK) return true;
    handoff->dimmed = true;
    uint8_t level = handoff->original / 3U;
    (void)rt_device_control(handoff->lcd, RTGRAPHIC_CTRL_SET_BRIGHTNESS, &level);
    rt_thread_mdelay(30);
    level = 0;
    (void)rt_device_control(handoff->lcd, RTGRAPHIC_CTRL_SET_BRIGHTNESS, &level);
    return true; /* The display never controls eligibility for reset. */
}

static void trace_reboot(void *context, uint32_t generation)
{
    uint32_t word = ((reboot_handoff_t *)context)->word;
    rt_kprintf("[ota-product] handoff_intent=%s saved_generation=%u\n",
        word == WF_OTA_ENTER_RECEIVER ? "receiver" : "healthy", generation);
}
static bool reboot(void *context)
{
    uint32_t word = ((reboot_handoff_t *)context)->word;
    if (HAL_Get_backup(RTC_BAKCUP_OTA_FORCE_MODE) != trial) return false;
    HAL_Set_backup(RTC_BAKCUP_OTA_FORCE_MODE, word);
    if (HAL_Get_backup(RTC_BAKCUP_OTA_FORCE_MODE) == word) HAL_PMU_Reboot();
    HAL_Set_backup(RTC_BAKCUP_OTA_FORCE_MODE, trial);
    return true;
}

typedef struct {
    uint32_t token;
    bool ready;
} usb_handoff_t;

static void usb_ready(void *context, uint32_t generation)
{
    usb_handoff_t *handoff = context;
    if (handoff->ready) return;
    handoff->ready = true;
    rt_kprintf("[ota-usb] ready token=%u slot=%c release=%u saved_generation=%u\n",
               handoff->token, 'A'+running, version, generation);
    /* Keep the existing exit holds and storage gates until RTS or timeout.
     * The trace callback runs with interrupts enabled. */
    rt_thread_mdelay(6000);
}

static bool usb_expired(void *context)
{
    return ((usb_handoff_t *)context)->ready;
}

void wf_product_ota_poll(wristflow_ui_shell_t *shell, bool display_active)
{
    rt_base_t level = rt_hw_interrupt_disable();
    enum ota_request kind = requested;
    uint32_t token = request_token;
    rt_hw_interrupt_enable(level);
    if (!display_active && kind != OTA_USB) return;
    if ((!trial || attempted) && kind == OTA_IDLE) return;
    wf_radio_policy_t radio = wristflow_product_ble_radio();
    if (trial) {
        bool busy = true;
        if (rt_tick_get() - first_frame < rt_tick_from_millisecond(3000) || !wf_radio_settled(&radio) ||
            !display || rt_device_control(display, RTGRAPHIC_CTRL_GET_BUSY, &busy) != RT_EOK || busy) return;
    }
    /* The screen-off path clears and pauses the UI power cache. Sample VBAT
     * once for this wired request without resuming display sampling. */
    wristflow_power_snapshot_t v = display_active ? wristflow_product_power_snapshot() :
        wristflow_product_power_voltage();
    if (trial && !v.voltage_valid) return;
    uint32_t word = trial ? WF_OTA_TRIAL_HEALTHY | (trial & WF_OTA_TRIAL_PAYLOAD) : WF_OTA_ENTER_RECEIVER;
    attempted = !!trial;
    usb_handoff_t handoff = {.token = token};
    wristflow_ui_shell_sync_settings_save(shell);
    if (wristflow_product_services_storage_ready() && !wristflow_product_services_storage_failed() &&
        !wf_product_runtime_failed() && wristflow_ui_shell_settings_save_state(shell) != WRISTFLOW_SAVE_FAILED &&
        v.voltage_valid && v.millivolts > 3600 && v.millivolts <= 4350) {
        if (!trial && display_active) lv_refr_now(NULL);
        if (kind == OTA_USB)
            wf_product_exit(false, radio.enabled, NULL, usb_ready, usb_expired, &handoff);
        else {
            lv_obj_t *entry = !trial ? wf_product_ota_notice_create(lv_layer_top(), WF_OTA_NOTICE_PREPARING, 0) : NULL;
            if (entry) lv_refr_now(NULL);
            reboot_handoff_t reboot_ui = {.word = word, .lcd = rt_device_find("lcd")};
            wf_product_exit(false, radio.enabled, prepare_reboot_display, trace_reboot, reboot, &reboot_ui);
            if (reboot_ui.dimmed)
                (void)rt_device_control(reboot_ui.lcd, RTGRAPHIC_CTRL_SET_BRIGHTNESS, &reboot_ui.original);
            if (entry) lv_obj_delete(entry);
        }
    }
    level = rt_hw_interrupt_disable();
    requested = OTA_IDLE;
    rt_hw_interrupt_enable(level);
    if (trial) wristflow_ui_shell_release_awake(shell, &trial_awake);
    if (kind == OTA_USB) {
        rt_kprintf("[ota-usb] %s token=%u\n", handoff.ready ? "expired" : "refused", token);
        return;
    }
    rt_kprintf("[ota-product] handoff refused slot=%c release=%u vbat=%u\n", 'A'+running, version, v.millivolts);
    if (!trial) wristflow_ui_shell_firmware_failed(shell);
}

static int wf_ota(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "status")) {
        rt_kprintf("[ota-usb] protocol=1 slot=%c release=%u trial=%u services=%u\n",
                   'A'+running, version, !!trial, services_ready);
        return RT_EOK;
    }
    if (argc == 2 && !strcmp(argv[1], "receiver")) {
        if (!request()) return -RT_EBUSY;
        wristflow_product_event_send(WF_EVENT_TIME);
        return RT_EOK;
    }
    if (argc == 3 && !strcmp(argv[1], "prepare") && strlen(argv[2]) <= 9 && argv[2][0]) {
        uint32_t token = 0;
        for (const char *p = argv[2]; *p; ++p) {
            if (*p < '0' || *p > '9') return -RT_EINVAL;
            token = token * 10 + (uint32_t)(*p - '0');
        }
        if (token && queue_request(OTA_USB, token)) {
            wristflow_product_event_send(WF_EVENT_TIME);
            return RT_EOK;
        }
        rt_kprintf("[ota-usb] refused token=%u\n", token);
        return -RT_EBUSY;
    }
    rt_kprintf("Usage: wf_ota status | receiver | prepare <token>\n");
    return -RT_EINVAL;
}
MSH_CMD_EXPORT(wf_ota, Product OTA status and UI-thread handoff);
#endif
