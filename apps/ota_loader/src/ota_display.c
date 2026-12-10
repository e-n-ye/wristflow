#include <rtconfig.h>
#ifdef WF_OTA_ANDROID_RECEIVER
#include <rtdevice.h>
#include <drv_lcd.h>
#include "ota_display.h"
#include "wristflow_ota_ui.h"

extern void lv_lcd_init(const char *name);

static const struct {
    const char *title;
    const char *hint;
} copy[] = {
    [WF_OTA_WAITING]        = {"等待手机连接", "在 SIFLI BLE 中选择此设备"},
    [WF_OTA_CONNECTED]      = {"手机已连接", "请在手机上选择升级包"},
    [WF_OTA_RECEIVING]      = {"正在接收更新", "请保持手机蓝牙连接"},
    [WF_OTA_VERIFYING]      = {"正在校验更新", "请保持手表供电"},
    [WF_OTA_INSTALLING]     = {"正在安装更新", "请勿关闭手表"},
    [WF_OTA_REBOOTING]      = {"即将重启", "重启后查看更新结果"},
    [WF_OTA_DISCONNECTED]   = {"手机连接已断开", "重新连接后请从头发送"},
    [WF_OTA_CANCELED]       = {"更新已取消", "在手机上可重新发送"},
    [WF_OTA_TIMEOUT]        = {"接收超时", "请在手机上重新发送"},
    [WF_OTA_BAD_PACKAGE]    = {"更新包无法使用", "请检查升级包并重试"},
    [WF_OTA_NOT_READY]      = {"暂不能升级", "请检查电量后重试"},
    [WF_OTA_INSTALL_FAILED] = {"安装失败", "返回表盘后重试"},
    [WF_OTA_RADIO_FAILED]   = {"蓝牙未就绪", "返回表盘后重试"},
};
static uint32_t display_state = WF_OTA_WAITING;
static int exit_progress = -1;
static bool reset_requested, reset_dimmed;
#define PHASE_MASK 0xffu
#define VALUE_SHIFT 8u
#define VALUE_MASK (UINT32_MAX >> VALUE_SHIFT)

/* A single-word mailbox. Producers never wait for the display worker or DMA. */
void wf_ota_display_publish(wf_ota_display_phase_t phase, uint8_t percent)
{
    __atomic_store_n(&display_state, (uint32_t)phase | ((uint32_t)percent << VALUE_SHIFT), __ATOMIC_RELAXED);
}

void wf_ota_display_disconnected(uint32_t last_activity_tick)
{
    __atomic_store_n(&display_state, WF_OTA_DISCONNECTED | (last_activity_tick << VALUE_SHIFT), __ATOMIC_RELAXED);
}

void wf_ota_display_exit_progress(int percent)
{
    __atomic_store_n(&exit_progress, percent, __ATOMIC_RELAXED);
}

static unsigned seconds_to_return(uint32_t last_activity_tick)
{
    /* Use the same interval as the radio worker. Truncated ticks still span the full idle window. */
    uint32_t elapsed = ((uint32_t)rt_tick_get() - last_activity_tick) & VALUE_MASK;
    uint32_t timeout = rt_tick_from_millisecond(WF_OTA_IDLE_TIMEOUT_MS);
    uint32_t remaining = elapsed < timeout ? timeout - elapsed : 0;
    return (remaining + RT_TICK_PER_SECOND - 1u) / RT_TICK_PER_SECOND;
}

static uint32_t tick_ms(void)
{
    return (uint32_t)rt_tick_get_millisecond();
}

static bool lcd_drained(rt_device_t lcd, uint32_t limit_ms)
{
    uint32_t start = tick_ms();
    do {
        bool busy = true;
        if (rt_device_control(lcd, RTGRAPHIC_CTRL_GET_BUSY, &busy) != RT_EOK) return false;
        if (!busy) return true;
        rt_thread_mdelay(5);
    } while (tick_ms() - start < limit_ms);
    return false;
}

void wf_ota_display_before_reset(void)
{
    __atomic_store_n(&reset_requested, true, __ATOMIC_RELEASE);
    uint32_t start = tick_ms();
    while (!__atomic_load_n(&reset_dimmed, __ATOMIC_ACQUIRE) && tick_ms() - start < 150)
        rt_thread_mdelay(5);
}

static void show(void *context)
{
    (void)context;
    rt_device_t lcd = rt_device_find("lcd");
    if (!lcd) return;
    lv_tick_set_cb(tick_ms);
    uint32_t opened = tick_ms();
    lv_lcd_init("lcd");
    rt_device_control(lcd, SF_GRAPHIC_CTRL_ASSERT_IF_DRAWTIMEOUT, (void *)2);
    uint8_t brightness = 0;
    rt_device_control(lcd, RTGRAPHIC_CTRL_SET_BRIGHTNESS, &brightness);
    wristflow_ota_ui_init(NULL);
    lv_obj_t *screen = screen_ota_receiver_create();
    if (!screen) return;
    lv_obj_t *title = lv_obj_find_by_name(screen, "ota_state");
    lv_obj_t *ring = lv_obj_find_by_name(screen, "ota_progress");
    lv_obj_t *value = lv_obj_find_by_name(screen, "ota_value");
    lv_obj_t *peer = lv_obj_find_by_name(screen, "ota_peer");
    lv_obj_t *icon = lv_obj_find_by_name(screen, "ota_icon");
    lv_obj_t *hint = lv_obj_find_by_name(screen, "ota_instructions");
    lv_obj_t *exit_hint = lv_obj_find_by_name(screen, "ota_exit");
    if (!title || !ring || !value || !peer || !icon || !hint || !exit_hint) return;

    uint32_t shown = UINT32_MAX;
    int shown_exit = -2;
    bool first_frame = true, lit = false;
    lv_screen_load(screen);
    for (;;) {
        uint32_t state = __atomic_load_n(&display_state, __ATOMIC_RELAXED);
        wf_ota_display_phase_t phase = state & PHASE_MASK;
        unsigned value_data = state >> VALUE_SHIFT;
        if (phase == WF_OTA_DISCONNECTED) value_data = seconds_to_return(value_data);
        uint32_t current = (value_data << VALUE_SHIFT) | phase;
        bool receiving = phase == WF_OTA_RECEIVING;
        bool transfer_complete = phase == WF_OTA_VERIFYING || phase == WF_OTA_INSTALLING ||
                                 phase == WF_OTA_REBOOTING;
        int exit = receiving || transfer_complete ? -1 : __atomic_load_n(&exit_progress, __ATOMIC_RELAXED);
        if (current != shown || exit != shown_exit) {
            if ((shown & PHASE_MASK) != phase) {
                lv_label_set_text_static(title, copy[phase].title);
                if (phase != WF_OTA_DISCONNECTED) lv_label_set_text_static(hint, copy[phase].hint);
                lv_obj_set_flag(value, LV_OBJ_FLAG_HIDDEN, !receiving);
                lv_obj_set_flag(peer, LV_OBJ_FLAG_HIDDEN, phase != WF_OTA_WAITING);
            }
            lv_obj_set_flag(icon, LV_OBJ_FLAG_HIDDEN, exit > 0 ||
                            (phase != WF_OTA_WAITING && phase != WF_OTA_CONNECTED && phase != WF_OTA_DISCONNECTED));
            lv_obj_set_flag(exit_hint, LV_OBJ_FLAG_HIDDEN, exit < 0);
            if (shown_exit < 0 || (exit > 0) != (shown_exit > 0))
                lv_label_set_text_static(exit_hint, exit > 0 ? "松开取消" : "长按侧键3秒退出");
            unsigned percent = receiving ? value_data : 0;
            if (receiving) lv_label_set_text_fmt(value, "%u%%", percent);
            if (phase == WF_OTA_DISCONNECTED)
                lv_label_set_text_fmt(hint, "%s\n%02u:%02u 后返回表盘", copy[phase].hint,
                                      value_data / 60u, value_data % 60u);
            unsigned arc = transfer_complete ? 100u : exit > 0 ? (unsigned)exit : percent;
            lv_arc_set_value(ring, arc);
            lv_obj_set_style_arc_opa(ring, arc ? LV_OPA_COVER : LV_OPA_TRANSP, LV_PART_INDICATOR);
            shown = current;
            shown_exit = exit;
        }
        if (first_frame) {
            lv_refr_now(NULL);
            bool drained = lcd_drained(lcd, 250);
            brightness = 80;
            if (!__atomic_load_n(&reset_requested, __ATOMIC_ACQUIRE))
                lit = rt_device_control(lcd, RTGRAPHIC_CTRL_SET_BRIGHTNESS, &brightness) == RT_EOK;
            first_frame = false;
            rt_kprintf("[ota-display] first_frame tick=%lu init_to_frame_ms=%lu drained=%u\n",
                (unsigned long)tick_ms(), (unsigned long)(tick_ms() - opened), drained);
        } else lv_timer_handler();
        if (__atomic_load_n(&reset_requested, __ATOMIC_ACQUIRE) &&
            !__atomic_load_n(&reset_dimmed, __ATOMIC_RELAXED)) {
            if (lit) {
                brightness = 24;
                rt_device_control(lcd, RTGRAPHIC_CTRL_SET_BRIGHTNESS, &brightness);
                rt_thread_mdelay(25);
            }
            brightness = 0;
            rt_device_control(lcd, RTGRAPHIC_CTRL_SET_BRIGHTNESS, &brightness);
            bool drained = lcd_drained(lcd, 35);
            rt_kprintf("[ota-display] before_reset tick=%lu drained=%u\n", (unsigned long)tick_ms(), drained);
            __atomic_store_n(&reset_dimmed, true, __ATOMIC_RELEASE);
        }
        rt_thread_mdelay(80);
    }
}

void wf_ota_display_start(void)
{
    /* Below ota_rx (22). LCD/LVGL work has no call into the OTA protocol. */
    rt_thread_t thread = rt_thread_create("ota_ui", show, NULL, 4096, 23, 10);
    if (thread) rt_thread_startup(thread);
}
#endif
