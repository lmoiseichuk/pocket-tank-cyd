/* cores3se_board.h - the M5Stack CoreS3 SE's supplies, resets and backlight,
 * which sit on its AXP2101 (0x34) and AW9523B (0x58) rather than on GPIOs. */
#ifndef CORES3SE_BOARD_H
#define CORES3SE_BOARD_H
#include <stdbool.h>
#include <stdint.h>
#include "driver/i2c_master.h"
bool cores3se_board_init(i2c_master_bus_handle_t bus);   /* before the panel and the touch */
void cores3se_backlight(uint8_t level);                  /* 0 = off */
bool cores3se_amp_reset(bool in_reset);                  /* the AW88298's reset line */
#endif
