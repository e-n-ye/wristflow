#include "product_hibernate.h"
#include <rtthread.h>
#include <rtdevice.h>
#include <board.h>
#include "bsp_board.h"
#include "bf0_pm.h"
#include "drv_gpio.h"
#include "drv_io.h"
#include "product_charger_bus.h"
#include "product_charger_detect.h"

static volatile bool touch_off;
enum { KEY_HOLD_TICKS = 64000, USB_WAKE_TICKS = 5 };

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
    *key = mode == PM_HIBERNATE_BOOT && (source & PMUC_WSR_PIN0) != 0;
    return mode == PM_HIBERNATE_BOOT;
}

void wf_product_hibernate_trace(void *context, uint32_t generation)
{
    (void)context;
    rt_kprintf("[shutdown] hibernate_intent saved=%lu key_ticks=%u usb_ticks=%u\n",
        (unsigned long)generation, KEY_HOLD_TICKS, USB_WAKE_TICKS);
}

bool wf_product_hibernate_enter(void *context)
{
    (void)context;
    if (rt_pin_read(BSP_KEY1_PIN) != PIN_LOW || !wf_product_charger_bus_off()) return false;

    int8_t key = HAL_HPAON_QueryWakeupPin(hwp_gpio1, BSP_KEY1_PIN);
    int8_t usb = HAL_HPAON_QueryWakeupPin(hwp_gpio1, WF_PRODUCT_VBUS_DET_PIN);
    if (key != 10 || usb != 20) return false;
    uint32_t control = hwp_pmuc->CR, wake = hwp_pmuc->WER, count = hwp_pmuc->WKUP_CNT;
    if (!(control & PMUC_CR_SEL_LPCLK)) return false; /* This BSP selects LRC32. */
    uint32_t rtc_pull_enable = hwp_rtc->PAWK1R, rtc_pull_select = hwp_rtc->PAWK2R;
    volatile uint32_t *const pads[] = {
        &hwp_pinmux1->PAD_PA31, &hwp_pinmux1->PAD_PA34, &hwp_pinmux1->PAD_PA38,
        &hwp_pinmux1->PAD_PA39, &hwp_pinmux1->PAD_PA40, &hwp_pinmux1->PAD_PA44
    };
    uint32_t pad_settings[sizeof pads / sizeof pads[0]];
    for (unsigned i = 0; i < sizeof pads / sizeof pads[0]; ++i) pad_settings[i] = *pads[i];
    const uint32_t sources = PMUC_WER_PIN0 | PMUC_WER_PIN1;
    const uint32_t wake_mask = sources | PMUC_WER_RTC | PMUC_WER_CHG | PMUC_WER_LOWBAT;
    uint32_t wake_count = (KEY_HOLD_TICKS << PMUC_WKUP_CNT_PIN0_CNT_Pos) |
        (USB_WAKE_TICKS << PMUC_WKUP_CNT_PIN1_CNT_Pos);
    /* Slot 0 counts the sustained high while the CPU is still in Hibernate. */
    hwp_pmuc->WKUP_CNT = wake_count;
    /* PA34 has a board pulldown. PA44's high-impedance divider must not
     * fight a PMU pull. HAL_PIN_Set also updates the 52x RTC pad pulls. */
    bool configured = HAL_PIN_Set(PAD_PA34, GPIO_A34, PIN_NOPULL, 1) == 0 &&
        HAL_PIN_Set(PAD_PA44, GPIO_A44, PIN_NOPULL, 1) == 0 &&
        HAL_PMU_DisableRtcWakeup() == HAL_OK &&
        HAL_PMU_SelectWakeupPin(0, key) == HAL_OK &&
        HAL_PMU_SelectWakeupPin(1, usb) == HAL_OK &&
        HAL_PMU_EnablePinWakeup(0, AON_PIN_MODE_HIGH) == HAL_OK &&
        HAL_PMU_EnablePinWakeup(1, AON_PIN_MODE_POS_EDGE) == HAL_OK;
    hwp_pmuc->CR &= ~PMUC_CR_PIN_RET;
    hwp_pmuc->WER &= ~(PMUC_WER_CHG | PMUC_WER_LOWBAT);
    if (!configured || (hwp_pmuc->WER & wake_mask) != sources || hwp_pmuc->WKUP_CNT != wake_count ||
        HAL_PIN_Set(PAD_PA31, GPIO_A31, PIN_NOPULL, 1) != 0 ||
        HAL_PIN_Set(PAD_PA39, GPIO_A39, PIN_NOPULL, 1) != 0 ||
        HAL_PIN_Set(PAD_PA40, GPIO_A40, PIN_NOPULL, 1) != 0 ||
        HAL_PIN_Set(PAD_PA38, GPIO_A38, PIN_PULLDOWN, 1) != 0 ||
        rt_pin_read(BSP_KEY1_PIN) != PIN_LOW) {
        hwp_pmuc->WER &= ~sources;
        for (unsigned i = 0; i < sizeof pads / sizeof pads[0]; ++i) *pads[i] = pad_settings[i];
        hwp_rtc->PAWK1R = rtc_pull_enable;
        hwp_rtc->PAWK2R = rtc_pull_select;
        hwp_pmuc->CR = control;
        hwp_pmuc->WKUP_CNT = count;
        hwp_pmuc->WER = wake;
        return false;
    }

    GPIO_InitTypeDef sensor_input = { .Mode = GPIO_MODE_INPUT, .Pull = GPIO_NOPULL, .Pin = 31 };
    HAL_GPIO_Init(hwp_gpio1, &sensor_input);
    sensor_input.Pin = 39;
    HAL_GPIO_Init(hwp_gpio1, &sensor_input);
    sensor_input.Pin = 40;
    HAL_GPIO_Init(hwp_gpio1, &sensor_input);
    BSP_GPIO_Set(30, 0, 1); /* Sensor LDO, downstream of VSYS_1. */
    BSP_GPIO_Set(38, 0, 1); /* Screen VBAT and upstream sensor/LCD rail. */
    HAL_PMU_EnterHibernate();
    return true;
}
