#ifndef WRISTFLOW_BOARD_LCD_H
#define WRISTFLOW_BOARD_LCD_H

#include <stdbool.h>

void wf_board_lcd_power_up(void);
void wf_board_lcd_power_down(bool keep_charger_bus);

#endif
