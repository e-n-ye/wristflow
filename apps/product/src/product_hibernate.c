#include "product_hibernate.h"
#include <rtthread.h>
#include <rtdevice.h>
#include <board.h>
#include "bsp_board.h"
#include "bf0_pm.h"
#include "drv_gpio.h"
#include "drv_io.h"
#include "product_charger_bus.h"
#include "wristflow_board.h"

static volatile bool touch_off;
enum { KEY_HOLD_TICKS = 64000 };
#ifdef WF_POWER_DIAG_PAIRED
static volatile bool retain_pins;
void wf_product_hibernate_retain_pins(bool retain) { retain_pins = retain; }

/* PMUC is always on, so a retained-pin Hibernate leaves PIN_RET set after the
 * wake. Release it before any device driver drives its pads. */
static int release_retained_pins(void)
{
    if (hwp_pmuc->CR & PMUC_CR_PIN_RET) {
        hwp_pmuc->CR &= ~PMUC_CR_PIN_RET;
        rt_kprintf("[shutdown] released retained pins\n");
    }
    return 0;
}
INIT_BOARD_EXPORT(release_retained_pins);
#endif

void __real_BSP_TP_PowerDown(void);
void __wrap_BSP_TP_PowerDown(void)
{
    __real_BSP_TP_PowerDown();
    touch_off = true;
}

bool wf_product_touch_off(void) { return touch_off; }
void wf_product_touch_off_begin(void) { touch_off = false; }

bool wf_product_hibernate_boot(bool *key)
{
    unsigned mode = SystemPowerOnModeGet();
    uint32_t source = pm_get_pwron_wakeup_src();
    rt_kprintf("[shutdown] boot mode=%u PMUC wake=%08lx\n", mode, (unsigned long)source);
    *key = mode == PM_HIBERNATE_BOOT && (source & WF_BOARD_SIDE_KEY_HIB_WSR) != 0;
    return mode == PM_HIBERNATE_BOOT;
}

void wf_product_hibernate_trace(void *context, uint32_t generation)
{
    (void)context;
    rt_kprintf("[shutdown] hibernate_intent saved=%lu key_ticks=%u usb_ticks=%u\n",
        (unsigned long)generation, KEY_HOLD_TICKS, WF_BOARD_CHARGE_PRESENT_HIB_TICKS);
}

bool wf_product_hibernate_enter(void *context)
{
    (void)context;
    const int key_released_level = WF_BOARD_SIDE_KEY_ACTIVE_HIGH ? PIN_LOW : PIN_HIGH;
    if (rt_pin_read(WF_BOARD_SIDE_KEY_PIN) != key_released_level || !wf_product_charger_bus_off()) return false;

    int8_t key = HAL_HPAON_QueryWakeupPin(GET_GPIO_INSTANCE(WF_BOARD_SIDE_KEY_PIN),
                                        GET_GPIOx_PIN(WF_BOARD_SIDE_KEY_PIN));
    int8_t usb = HAL_HPAON_QueryWakeupPin(GET_GPIO_INSTANCE(WF_BOARD_CHARGE_PRESENT_PIN),
                                        GET_GPIOx_PIN(WF_BOARD_CHARGE_PRESENT_PIN));
    if (key != WF_BOARD_SIDE_KEY_AON_INDEX || usb != WF_BOARD_CHARGE_PRESENT_AON_INDEX) return false;
    uint32_t control = hwp_pmuc->CR, wake = hwp_pmuc->WER, count = hwp_pmuc->WKUP_CNT;
    if (!(control & PMUC_CR_SEL_LPCLK)) return false; /* This BSP selects LRC32. */
    uint32_t rtc_pull_enable = hwp_rtc->PAWK1R, rtc_pull_select = hwp_rtc->PAWK2R;
    volatile uint32_t *const pads[] = {
        &WF_BOARD_IMU_INT1_PAD_REG, &WF_BOARD_SIDE_KEY_PAD_REG, &WF_BOARD_DISPLAY_MAIN_EN_PAD_REG,
        &WF_BOARD_SENSOR_SDA_PAD_REG, &WF_BOARD_SENSOR_SCL_PAD_REG, &WF_BOARD_CHARGE_PRESENT_PAD_REG
    };
    uint32_t pad_settings[sizeof pads / sizeof pads[0]];
    for (unsigned i = 0; i < sizeof pads / sizeof pads[0]; ++i) pad_settings[i] = *pads[i];
    const uint32_t sources = WF_BOARD_SIDE_KEY_HIB_WER | WF_BOARD_CHARGE_PRESENT_HIB_WER;
    const uint32_t wake_mask = sources | PMUC_WER_RTC | PMUC_WER_CHG | PMUC_WER_LOWBAT;
    uint32_t wake_count = (KEY_HOLD_TICKS << WF_BOARD_SIDE_KEY_HIB_COUNT_POS) |
        (WF_BOARD_CHARGE_PRESENT_HIB_TICKS << WF_BOARD_CHARGE_PRESENT_HIB_COUNT_POS);
    /* Slot 0 counts the sustained high while the CPU is still in Hibernate. */
    hwp_pmuc->WKUP_CNT = wake_count;
    /* PA34 has a board pulldown. PA44's high-impedance divider must not
     * fight a PMU pull. HAL_PIN_Set also updates the 52x RTC pad pulls. */
    bool configured = HAL_PIN_Set(WF_BOARD_SIDE_KEY_PAD, WF_BOARD_SIDE_KEY_GPIO, PIN_NOPULL, WF_BOARD_GPIO_PORT_A) == 0 &&
        HAL_PIN_Set(WF_BOARD_CHARGE_PRESENT_PAD, WF_BOARD_CHARGE_PRESENT_GPIO, PIN_NOPULL, WF_BOARD_GPIO_PORT_A) == 0 &&
        HAL_PMU_DisableRtcWakeup() == HAL_OK &&
        HAL_PMU_SelectWakeupPin(WF_BOARD_SIDE_KEY_HIB_SLOT, key) == HAL_OK &&
        HAL_PMU_SelectWakeupPin(WF_BOARD_CHARGE_PRESENT_HIB_SLOT, usb) == HAL_OK &&
        HAL_PMU_EnablePinWakeup(WF_BOARD_SIDE_KEY_HIB_SLOT,
                                WF_BOARD_SIDE_KEY_ACTIVE_HIGH ? AON_PIN_MODE_HIGH : AON_PIN_MODE_LOW) == HAL_OK &&
        HAL_PMU_EnablePinWakeup(WF_BOARD_CHARGE_PRESENT_HIB_SLOT, WF_BOARD_CHARGE_PRESENT_HIB_MODE) == HAL_OK;
    hwp_pmuc->CR &= ~PMUC_CR_PIN_RET;
    hwp_pmuc->WER &= ~(PMUC_WER_CHG | PMUC_WER_LOWBAT);
    if (!configured || (hwp_pmuc->WER & wake_mask) != sources || hwp_pmuc->WKUP_CNT != wake_count ||
        HAL_PIN_Set(WF_BOARD_IMU_INT1_PAD, WF_BOARD_IMU_INT1_GPIO, PIN_NOPULL, WF_BOARD_GPIO_PORT_A) != 0 ||
        HAL_PIN_Set(WF_BOARD_SENSOR_SDA_PAD, WF_BOARD_SENSOR_SDA_GPIO, PIN_NOPULL, WF_BOARD_GPIO_PORT_A) != 0 ||
        HAL_PIN_Set(WF_BOARD_SENSOR_SCL_PAD, WF_BOARD_SENSOR_SCL_GPIO, PIN_NOPULL, WF_BOARD_GPIO_PORT_A) != 0 ||
        HAL_PIN_Set(WF_BOARD_DISPLAY_MAIN_EN_PAD, WF_BOARD_DISPLAY_MAIN_EN_GPIO, PIN_PULLDOWN, WF_BOARD_GPIO_PORT_A) != 0 ||
        rt_pin_read(WF_BOARD_SIDE_KEY_PIN) != key_released_level) {
        hwp_pmuc->WER &= ~sources;
        for (unsigned i = 0; i < sizeof pads / sizeof pads[0]; ++i) *pads[i] = pad_settings[i];
        hwp_rtc->PAWK1R = rtc_pull_enable;
        hwp_rtc->PAWK2R = rtc_pull_select;
        hwp_pmuc->CR = control;
        hwp_pmuc->WKUP_CNT = count;
        hwp_pmuc->WER = wake;
        return false;
    }

    GPIO_InitTypeDef sensor_input = { .Mode = GPIO_MODE_INPUT, .Pull = GPIO_NOPULL, .Pin = WF_BOARD_IMU_INT1_NUMBER };
    HAL_GPIO_Init(GET_GPIO_INSTANCE(WF_BOARD_IMU_INT1_PIN), &sensor_input);
    sensor_input.Pin = WF_BOARD_SENSOR_SDA_NUMBER;
    HAL_GPIO_Init(GET_GPIO_INSTANCE(GET_PIN(WF_BOARD_GPIO_PORT_A, WF_BOARD_SENSOR_SDA_NUMBER)), &sensor_input);
    sensor_input.Pin = WF_BOARD_SENSOR_SCL_NUMBER;
    HAL_GPIO_Init(GET_GPIO_INSTANCE(GET_PIN(WF_BOARD_GPIO_PORT_A, WF_BOARD_SENSOR_SCL_NUMBER)), &sensor_input);
    BSP_GPIO_Set(WF_BOARD_SENSOR_EN_NUMBER, 0, WF_BOARD_GPIO_PORT_A); /* Sensor LDO, downstream of VSYS_1. */
    BSP_GPIO_Set(WF_BOARD_DISPLAY_MAIN_EN_NUMBER, 0, WF_BOARD_GPIO_PORT_A); /* Screen VBAT and upstream sensor/LCD rail. */
#ifdef WF_POWER_DIAG_PAIRED
    /* Set last, after the final pad writes, so the retained states are the ones above. */
    if (retain_pins) hwp_pmuc->CR |= PMUC_CR_PIN_RET;
#endif
    HAL_PMU_EnterHibernate();
    return true;
}
