#ifndef   __BORD_H__
#define   __BORD_H__



#include  "stm32f4xx_gpio.h"
#include  "stm32f4xx_rcc.h"
#include  "stm32f4xx_adc.h"
#include  "stm32f4xx_rcc.h"
#include  "stm32f4xx_dma.h"
#include  "stm32f4xx_i2c.h"
#include  "stm32f4xx_spi.h"
#include  "stm32f4xx_PWR.h"
#include  "stm32f4xx_USART.h"
#include     "misc.h"
#include  "stm32f4xx_tim.h"
#include  "stm32f4xx_rtc.h"

void  bord_lowlevel_init(void);
void  bord_init(void);
void   vAssertCalled(const char *str, int line);

#endif   /*   __BORD_H__  */
