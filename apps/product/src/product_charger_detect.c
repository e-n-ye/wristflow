#include "product_charger_detect.h"
#include <rtdevice.h>
#include "bf0_hal.h"
#include "bf0_pm.h"
#include "drv_gpio.h"
#include "wristflow_board.h"
#if defined(RT_USING_PM) && defined(WF_DEV_USB_UART)
#include "product_pm.h"
#include <rthw.h>
#endif

/* Locked Huangshan board.conf / bsp_pinmux: PA44 is VBUS_DET. Only restore
 * the SDK's detection/wakeup path, never its automatic 4215mV setup. */
static void (*notify)(void);
static int8_t wake_pin = -1;
static bool attached;
#if defined(RT_USING_PM) && defined(WF_DEV_USB_UART)
static void update_usb_uart(void)
{
    /* Sample and publish together so startup cannot overwrite a newer edge. */
    rt_base_t level = rt_hw_interrupt_disable();
    wristflow_product_pm_usb_uart(rt_pin_read(WF_BOARD_CHARGE_PRESENT_PIN) == PIN_HIGH);
    rt_hw_interrupt_enable(level);
}
#endif

static void changed(void *context)
{
    (void)context;
#if defined(RT_USING_PM) && defined(WF_DEV_USB_UART)
    update_usb_uart();
#endif
    if (notify) notify();
}

void wristflow_product_charger_detect_stop(void)
{
    rt_pin_irq_enable(WF_BOARD_CHARGE_PRESENT_PIN, 0);
    if (attached) rt_pin_detach_irq(WF_BOARD_CHARGE_PRESENT_PIN);
    attached = false;
    if (wake_pin >= 0) pm_disable_pin_wakeup(wake_pin);
    wake_pin = -1;
    notify = RT_NULL;
#if defined(RT_USING_PM) && defined(WF_DEV_USB_UART)
    wristflow_product_pm_usb_uart(false);
#endif
}

bool wristflow_product_charger_detect_start(void (*callback)(void))
{
    if (!callback || attached) return false;
    rt_pin_mode(WF_BOARD_CHARGE_PRESENT_PIN, PIN_MODE_INPUT);
    wake_pin = HAL_HPAON_QueryWakeupPin(GET_GPIO_INSTANCE(WF_BOARD_CHARGE_PRESENT_PIN), GET_GPIOx_PIN(WF_BOARD_CHARGE_PRESENT_PIN));
    if (wake_pin < 0 || pm_enable_pin_wakeup(wake_pin, AON_PIN_MODE_DOUBLE_EDGE) != RT_EOK) {
        wake_pin = -1;
        return false;
    }
    notify = callback;
    if (rt_pin_attach_irq(WF_BOARD_CHARGE_PRESENT_PIN, PIN_IRQ_MODE_RISING_FALLING, changed, RT_NULL) != RT_EOK)
        goto failed;
    attached = true;
    if (rt_pin_irq_enable(WF_BOARD_CHARGE_PRESENT_PIN, 1) != RT_EOK) goto failed;
#if defined(RT_USING_PM) && defined(WF_DEV_USB_UART)
    update_usb_uart();
#endif
    return true;
failed:
    wristflow_product_charger_detect_stop();
    return false;
}
