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

bool wf_product_hibernate_enter(void *context, uint32_t generation)
{
    (void)context;
    if (rt_pin_read(BSP_KEY1_PIN) != PIN_LOW || !wf_product_charger_bus_off()) return false;

    int8_t key = HAL_HPAON_QueryWakeupPin(hwp_gpio1, BSP_KEY1_PIN);
    int8_t usb = HAL_HPAON_QueryWakeupPin(hwp_gpio1, WF_PRODUCT_VBUS_DET_PIN);
    if (key != 10 || usb != 20) return false;
    uint32_t control = hwp_pmuc->CR, wake = hwp_pmuc->WER, count = hwp_pmuc->WKUP_CNT;
    const uint32_t sources = PMUC_WER_PIN0 | PMUC_WER_PIN1;
    const uint32_t wake_mask = sources | PMUC_WER_RTC | PMUC_WER_CHG | PMUC_WER_LOWBAT;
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
    hwp_pmuc->WKUP_CNT = 0x00050005; /* Locked 52x SDK example. */
    if (!configured || (hwp_pmuc->WER & wake_mask) != sources ||
        HAL_PIN_Set(PAD_PA31, GPIO_A31, PIN_NOPULL, 1) != 0 ||
        HAL_PIN_Set(PAD_PA39, GPIO_A39, PIN_NOPULL, 1) != 0 ||
        HAL_PIN_Set(PAD_PA40, GPIO_A40, PIN_NOPULL, 1) != 0 ||
        HAL_PIN_Set(PAD_PA38, GPIO_A38, PIN_PULLDOWN, 1) != 0 ||
        rt_pin_read(BSP_KEY1_PIN) != PIN_LOW) {
        hwp_pmuc->CR = control;
        hwp_pmuc->WER = wake;
        hwp_pmuc->WKUP_CNT = count;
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
    rt_kprintf("[shutdown] hibernate saved=%lu CR=%08lx WER=%08lx\n",
        (unsigned long)generation, (unsigned long)hwp_pmuc->CR, (unsigned long)hwp_pmuc->WER);
    HAL_PMU_EnterHibernate();
    return true;
}
