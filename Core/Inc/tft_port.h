#ifndef Port_tft
#define Port_tft
#include "tft_driver.h"

extern tft_dev_t my_tft;

void tft_port_init(void);
static void stm32_spi_set_16bit(void);
static void stm32_spi_set_8bit(void);
#endif