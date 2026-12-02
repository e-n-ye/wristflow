#include "product_charger_bus.h"
#include <rtdevice.h>
#include "bsp_board.h"
#include "wristflow_board.h"

#if !defined(WF_BOARD_CHARGER_I2C_SHARED_SCREEN_3V3) || !defined(LCD_USING_CO5300)
#error "Shared charger/LCD lease is scoped to the locked CO5300 Huangshan board"
#endif

/* Locked sf32lb52-lchspi-ulp_base/bsp_lcd_tp.c owns PA26 and remaps PA10/11
 * on LCD power-down. R42/R43 pull charger I2C up to shared VCC_3V3. Serialize
 * LCD transitions with all registered I2C clients; never blink that rail under
 * an active/unconfirmed charger session. No SDK source is modified. */
static volatile bool leased;
static bool prepared;
static volatile bool lcd_on = true;
void __real_BSP_LCD_PowerDown(void);
void __real_BSP_LCD_PowerUp(void);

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
        __real_BSP_LCD_PowerDown();
    }
    else {
        /* Same locked board's CO5300 sequence, omitting only PA26 LOW and the
         * PA10/11 GPIO remap. The panel/reset/audio and LCD pins still go off. */
        BSP_GPIO_Set(WF_BOARD_LCD_RESET_NUMBER, 0, WF_BOARD_GPIO_PORT_A);
        BSP_GPIO_Set(WF_BOARD_LCD_VADD_EN_NUMBER, 0, WF_BOARD_GPIO_PORT_A);
        BSP_GPIO_Set(WF_BOARD_AUDIO_PA_EN_NUMBER, 0, WF_BOARD_GPIO_PORT_A);
        const int pads[] = {
            WF_BOARD_LCD_RESET_PAD, WF_BOARD_LCD_VADD_EN_PAD, WF_BOARD_LCD_TE_PAD,
            WF_BOARD_LCD_CS_PAD, WF_BOARD_LCD_CLK_PAD, WF_BOARD_LCD_D0_PAD,
            WF_BOARD_LCD_D1_PAD, WF_BOARD_LCD_D2_PAD, WF_BOARD_LCD_D3_PAD, WF_BOARD_AUDIO_PA_EN_PAD
        };
        const int pins[] = {
            WF_BOARD_LCD_RESET_GPIO, WF_BOARD_LCD_VADD_EN_GPIO, WF_BOARD_LCD_TE_GPIO,
            WF_BOARD_LCD_CS_GPIO, WF_BOARD_LCD_CLK_GPIO, WF_BOARD_LCD_D0_GPIO,
            WF_BOARD_LCD_D1_GPIO, WF_BOARD_LCD_D2_GPIO, WF_BOARD_LCD_D3_GPIO, WF_BOARD_AUDIO_PA_EN_GPIO
        };
        for (unsigned i = 0; i < sizeof pads / sizeof *pads; ++i)
            HAL_PIN_Set(pads[i], pins[i], PIN_PULLDOWN, WF_BOARD_GPIO_PORT_A);
    }
    lcd_on = false;
    rt_mutex_release(&bus->lock);
}

void __wrap_BSP_LCD_PowerUp(void)
{
    struct rt_i2c_bus_device *bus = lcd_lock();
    if (!bus) return;
    __real_BSP_LCD_PowerUp();
    lcd_on = true;
    rt_mutex_release(&bus->lock);
}
