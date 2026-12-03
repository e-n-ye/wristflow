#include "product_charger_bus.h"
#include <rtdevice.h>
#include "bsp_board.h"
#include "wristflow_board.h"
#include "wristflow_lcd.h"

#if !defined(WF_BOARD_CHARGER_I2C_SHARED_SCREEN_3V3) || !defined(LCD_USING_CO5300)
#error "Shared charger/LCD lease is scoped to the locked CO5300 Huangshan board"
#endif

/* R42/R43 pull charger I2C up to the display's shared VCC_3V3. Serialize
 * LCD transitions with all registered I2C clients; never blink that rail under
 * an active/unconfirmed charger session. No SDK source is modified. */
static volatile bool leased;
static bool prepared;
static volatile bool lcd_on = true;

bool wf_product_lcd_off(void) { return !lcd_on; }
bool wf_product_charger_bus_off(void) { return !lcd_on && !leased; }

bool wristflow_product_charger_bus_prepare_locked(void)
{
    if (leased && prepared) return true;
    /* Mark responsibility before partial configuration; a failed stop retains
     * the lease. Rail first, then pull-ups/mux, to avoid powering an off rail. */
    leased = true;
    BSP_GPIO_Set(WF_BOARD_SCREEN_3V3_EN_NUMBER, 1, WF_BOARD_GPIO_PORT_A);
    rt_thread_mdelay(5);
    prepared = HAL_PIN_Set(WF_BOARD_CHARGER_SCL_PAD, WF_BOARD_CHARGER_SCL_MUX, PIN_PULLUP, WF_BOARD_GPIO_PORT_A) == 0;
    prepared = HAL_PIN_Set(WF_BOARD_CHARGER_SDA_PAD, WF_BOARD_CHARGER_SDA_MUX, PIN_PULLUP, WF_BOARD_GPIO_PORT_A) == 0 && prepared;
    return prepared;
}

bool wristflow_product_charger_bus_release(void)
{
    struct rt_i2c_bus_device *bus = rt_i2c_bus_device_find(WF_BOARD_CHARGER_I2C_NAME);
    if (!bus) return !leased;
    if (rt_mutex_take(&bus->lock, RT_WAITING_FOREVER) != RT_EOK) return false;
    if (leased && !lcd_on) {
        prepared = false;
        /* Match the board's off state, with internal pull-ups removed first. */
        bool ok = HAL_PIN_Set(WF_BOARD_CHARGER_SCL_PAD, WF_BOARD_CHARGER_SCL_GPIO, PIN_PULLDOWN, WF_BOARD_GPIO_PORT_A) == 0;
        ok = HAL_PIN_Set(WF_BOARD_CHARGER_SDA_PAD, WF_BOARD_CHARGER_SDA_GPIO, PIN_PULLDOWN, WF_BOARD_GPIO_PORT_A) == 0 && ok;
        if (!ok) { rt_mutex_release(&bus->lock); return false; }
#ifndef RT_USING_SPI_MSD
        BSP_GPIO_Set(WF_BOARD_SCREEN_3V3_EN_NUMBER, 0, WF_BOARD_GPIO_PORT_A);
#endif
    }
    leased = false;
    prepared = false;
    rt_mutex_release(&bus->lock);
    return true;
}

static struct rt_i2c_bus_device *lcd_lock(void)
{
    struct rt_i2c_bus_device *bus = rt_i2c_bus_device_find(WF_BOARD_CHARGER_I2C_NAME);
    if (bus && rt_mutex_take(&bus->lock, RT_WAITING_FOREVER) != RT_EOK) {
        rt_kprintf("[charger-bus] LCD transition lock failed; retain shared power\n");
        return RT_NULL;
    }
    return bus;
}

void __wrap_BSP_LCD_PowerDown(void)
{
    struct rt_i2c_bus_device *bus = lcd_lock();
    if (!bus) return; /* Product always configures i2c2; do not cut unknown ownership. */
    if (!leased) {
        /* Remove the internal pull-ups before the BSP cuts their rail. */
        if (HAL_PIN_Set(WF_BOARD_CHARGER_SCL_PAD, WF_BOARD_CHARGER_SCL_GPIO, PIN_PULLDOWN, WF_BOARD_GPIO_PORT_A) != 0 ||
            HAL_PIN_Set(WF_BOARD_CHARGER_SDA_PAD, WF_BOARD_CHARGER_SDA_GPIO, PIN_PULLDOWN, WF_BOARD_GPIO_PORT_A) != 0) {
            rt_mutex_release(&bus->lock);
            return;
        }
    }
    wf_board_lcd_power_down(leased);
    lcd_on = false;
    rt_mutex_release(&bus->lock);
}

void __wrap_BSP_LCD_PowerUp(void)
{
    struct rt_i2c_bus_device *bus = lcd_lock();
    if (!bus) return;
    wf_board_lcd_power_up();
    lcd_on = true;
    rt_mutex_release(&bus->lock);
}
