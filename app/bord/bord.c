#include "stm32f4xx.h"                  // Device header
#include <stdint.h>
#include <stdio.h>
#include  "bord.h"
#include "time_tick.h"
#include "font.h"
#include  "bord.h"
#include  "esp_at.h"
#include  "usart.h"
#include   "sht30.h"
#include   "rtc.h"
void  bord_lowlevel_init(void)
{
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2,ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1,ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1,ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2,ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6,ENABLE);
}



void  bord_init(void)
{   time_delay_init();
     rtc_init();
    usart_init();
    esp_at_init();
    sht30_init();
    
    printf("[SYS] build date:%s  %s \r\n",__DATE__,__TIME__);

}


int fputc(int ch, FILE *f)
{    
    USART_SendData(USART1, (uint8_t)ch);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
    return ch;
}

void   vAssertCalled(const char *str, int line)
{
      printf("str  %d",line);

}
