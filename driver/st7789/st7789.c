#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "stm32f4xx.h"
#include "time_tick.h"
#include "st7789.h"
#include "font.h"
#include "image.h"
#include  "bord.h"
#include "freertos.h"
#include  "task.h"
#include  "semphr.h"
// CLK —— PB13
// MOSI —— PC3
// MISO —— PC2
// CS —— PE2
// RESET —— PE3
// DC —— PE4
// BL —— PE5

#define CS_PORT     GPIOE
#define CS_PIN      GPIO_Pin_2
#define RESET_PORT  GPIOE
#define RESET_PIN   GPIO_Pin_3
#define DC_PORT     GPIOE
#define DC_PIN      GPIO_Pin_4
#define BL_PORT     GPIOE
#define BL_PIN      GPIO_Pin_5

#define delay_us(x) cpu_delay_us(x)
#define delay_ms(x) cpu_delay_ms(x)

static void st7789_init_display(void);
 SemaphoreHandle_t   st7789_write_gram;


void st7789_init(void)
{   st7789_write_gram=xSemaphoreCreateBinary();
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_StructInit(&GPIO_InitStruct);
    
    GPIO_SetBits(GPIOE, GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5);
//    GPIO_ResetBits(BL_PORT, BL_PIN);
    
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_High_Speed;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_Init(GPIOE, &GPIO_InitStruct);
    
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_High_Speed;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_13;
    GPIO_Init(GPIOB, &GPIO_InitStruct);
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3;
    GPIO_Init(GPIOC, &GPIO_InitStruct);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource13, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource2, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource3, GPIO_AF_SPI2);
    
    SPI_InitTypeDef SPI_InitStruct;
    SPI_StructInit(&SPI_InitStruct);
    SPI_InitStruct.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
    SPI_InitStruct.SPI_Mode = SPI_Mode_Master;
    SPI_InitStruct.SPI_DataSize = SPI_DataSize_8b;
    SPI_InitStruct.SPI_CPOL = SPI_CPOL_Low;
    SPI_InitStruct.SPI_CPHA = SPI_CPHA_1Edge;
    SPI_InitStruct.SPI_NSS = SPI_NSS_Soft;
    SPI_InitStruct.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;
    SPI_InitStruct.SPI_FirstBit = SPI_FirstBit_MSB;
    SPI_Init(SPI2, &SPI_InitStruct);
    SPI_DMACmd(SPI2,SPI_I2S_DMAReq_Tx,ENABLE);
    SPI_Cmd(SPI2, ENABLE);
    st7789_init_display();
}

static void st7789_write_register(uint8_t reg, uint8_t data[], uint16_t length)
{    SPI_DataSizeConfig(SPI2,SPI_DataSize_8b);
    GPIO_ResetBits(CS_PORT, CS_PIN);
    
    GPIO_ResetBits(DC_PORT, DC_PIN);
    SPI_SendData(SPI2, reg);
    while (SPI_GetFlagStatus(SPI2, SPI_FLAG_TXE) == RESET);
    while (SPI_GetFlagStatus(SPI2, SPI_FLAG_BSY) != RESET);
    
    GPIO_SetBits(DC_PORT, DC_PIN);
    for (uint16_t i = 0; i < length; i++)
    {
        SPI_SendData(SPI2, data[i]);
        while (!SPI_GetFlagStatus(SPI2, SPI_FLAG_TXE));
    }
    while (SPI_GetFlagStatus(SPI2, SPI_FLAG_BSY) != RESET);
    
    GPIO_SetBits(CS_PORT, CS_PIN);
}

static  void  st7789_write_rgam(uint32_t length,uint8_t data[],uint8_t single_colour)     // 由于刷一次屏要156000字节  而DMA一次只能传131070字节 需要分两次来	                                                               //
{     SPI_DataSizeConfig(SPI2,SPI_DataSize_16b);
	
	GPIO_ResetBits(CS_PORT,CS_PIN);
    GPIO_SetBits(DC_PORT,DC_PIN);	
   length=length/2;	                                             //传过来的length参数是基于一个字节来数的，现在是半字传输需÷2                 
  do 
  {	
   uint32_t  check_length = length < 65535? length:65535;	  
    DMA_InitTypeDef   DMA_InitStructure;
   DMA_StructInit(&DMA_InitStructure);
   DMA_InitStructure.DMA_BufferSize=check_length;
   DMA_InitStructure.DMA_Channel=DMA_Channel_0;
   DMA_InitStructure.DMA_DIR=DMA_DIR_MemoryToPeripheral;
   DMA_InitStructure.DMA_Memory0BaseAddr=(uint32_t)data;
   DMA_InitStructure.DMA_FIFOMode=DMA_FIFOMode_Disable;	
   DMA_InitStructure.DMA_MemoryDataSize=DMA_MemoryDataSize_HalfWord;
   DMA_InitStructure.DMA_MemoryInc= single_colour?DMA_MemoryInc_Disable :DMA_MemoryInc_Enable;
   DMA_InitStructure.DMA_Mode=DMA_Mode_Normal;
   DMA_InitStructure.DMA_PeripheralBaseAddr=(uint32_t)&(SPI2->DR);
   DMA_InitStructure.DMA_PeripheralDataSize=DMA_PeripheralDataSize_HalfWord;
   DMA_InitStructure.DMA_PeripheralInc=DMA_PeripheralInc_Disable;
   DMA_InitStructure.DMA_Priority=DMA_Priority_Medium;
   
   DMA_Init(DMA1_Stream4,&DMA_InitStructure);
  DMA_ITConfig(DMA1_Stream4,DMA_FLAG_TCIF4,ENABLE);
  while (xSemaphoreTake(st7789_write_gram, 0) == pdPASS) { }   /* 丢掉上一次残留的 token */
 
    DMA_ClearFlag(DMA1_Stream4, DMA_FLAG_TCIF4);             /* 清掉旧标志，防止刚使能就假完成 */	   
   DMA_Cmd(DMA1_Stream4,ENABLE);
	  
   NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
   NVIC_InitTypeDef	NVIC_InitStructure;
   NVIC_InitStructure.NVIC_IRQChannel=DMA1_Stream4_IRQn;
   NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;
   NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=5;
   NVIC_InitStructure.NVIC_IRQChannelSubPriority=0;
   NVIC_Init(&NVIC_InitStructure);
	  length=length -check_length;
	 if(length>0 && single_colour==RESET )	
	if (xSemaphoreTake(st7789_write_gram, pdMS_TO_TICKS(100)) != pdPASS)
    {
        printf("[LCD] dma timeout, left=%u\r\n", (unsigned)length);
        break;                                                /* 别死等，宁可这一帧花掉 */
    }
    while (SPI_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) == SET);
  }while(length>0);
  
   while(SPI_GetFlagStatus(SPI2,SPI_I2S_FLAG_BSY)==SET);
   GPIO_SetBits(CS_PORT,CS_PIN);
}	



static void st7789_reset(void)
{
    GPIO_ResetBits(RESET_PORT, RESET_PIN);
     vTaskDelay(pdMS_TO_TICKS(2));         //至少延迟2us
    GPIO_SetBits(RESET_PORT, RESET_PIN);
    vTaskDelay(pdMS_TO_TICKS(120)); 
}

static void st7789_set_backlight(bool on)
{
    GPIO_WriteBit(BL_PORT, BL_PIN, on ? Bit_SET : Bit_RESET);
}

static void st7789_init_display(void)
{
    st7789_reset();
    
    st7789_write_register(0x11, NULL, 0);
     vTaskDelay(pdMS_TO_TICKS(5));
    
    st7789_write_register(0x36, (uint8_t[]){0x00}, 1);
    st7789_write_register(0x3A, (uint8_t[]){0x55}, 1);
    st7789_write_register(0xB7, (uint8_t[]){0x46}, 1);
    st7789_write_register(0xBB, (uint8_t[]){0x1B}, 1);
    st7789_write_register(0xC0, (uint8_t[]){0x2C}, 1);
    st7789_write_register(0xC2, (uint8_t[]){0x01}, 1);
    st7789_write_register(0xC4, (uint8_t[]){0x20}, 1);
    st7789_write_register(0xC6, (uint8_t[]){0x0F}, 1);
    st7789_write_register(0xD0, (uint8_t[]){0xA4,0xA1}, 2);
    st7789_write_register(0xD6, (uint8_t[]){0xA1}, 1);
    st7789_write_register(0xE0, (uint8_t[]){0xF0,0x00,0x06,0x04,0x05,0x05,0x31,0x44,0x48,0x36,0x12,0x12,0x2B,0x34}, 14);
    st7789_write_register(0xE1, (uint8_t[]){0xF0,0x0B,0x0F,0x0F,0x0D,0x26,0x31,0x43,0x47,0x38,0x14,0x14,0x2C,0x32}, 14);
    st7789_write_register(0x20, NULL, 0);
    st7789_write_register(0x29, NULL, 0);
    
    st7789_fill_color(0, 0, ST7789_WIDTH - 1, ST7789_HEIGHT - 1, 0x0000);
    st7789_set_backlight(true);
}

static bool in_screen_range(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    if (x1 >= ST7789_WIDTH || y1 >= ST7789_HEIGHT)
        return false;
    if (x2 >= ST7789_WIDTH || y2 >= ST7789_HEIGHT)
        return false;
    if (x1 > x2 || y1 > y2)
        return false;

    return true;
}

static void st7789_set_range_and_prepare_gram(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    st7789_write_register(0x2A, (uint8_t[]){(x1 >> 8) & 0xff, x1 & 0xff, (x2 >> 8) & 0xff, x2 & 0xff}, 4);
    st7789_write_register(0x2B, (uint8_t[]){(y1 >> 8) & 0xff, y1 & 0xff, (y2 >> 8) & 0xff, y2 & 0xff}, 4);
    st7789_write_register(0x2C, NULL, 0);
}

void st7789_fill_color(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    if (!in_screen_range(x1, y1, x2, y2))
        return;
    
    st7789_set_range_and_prepare_gram(x1, y1, x2, y2);
    
    uint32_t pixels = (x2 - x1 + 1) * (y2 - y1 + 1);

    st7789_write_rgam(pixels*2,(uint8_t *)&color,1);
 
}

static void st7789_draw_font(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint8_t *model, uint16_t color, uint16_t bg_color)
{   
    static uint8_t buffer[76*76*2];
    uint8_t * pbuffer=buffer;
    uint16_t colour=0;	
    uint16_t bytes_per_row = (width + 7) / 8;
    
    st7789_set_range_and_prepare_gram(x, y, x + width - 1, y + height - 1);
	for (uint16_t row = 0; row < height; row++)
	{
		const uint8_t *row_data = model + row * bytes_per_row;
		for (uint16_t col = 0; col < width; col++)
		{
			uint8_t pixel = row_data[col / 8] & (1 << (7 - col % 8));
			colour= pixel ? color: bg_color;
		
            
                 *(pbuffer++)=colour&0xFF;
		     *(pbuffer++)=(colour>>8)&0xFF;
            }
	}
	st7789_write_rgam(width*height*2,buffer,0);
}

static void st7789_write_ascii(uint16_t x, uint16_t y, char ch, uint16_t color, uint16_t bg_color, const font_t *font)
{
    if (font == NULL || font->ascii_model == NULL)
        return;
    
    uint16_t fheight = font->size, fwidth = font->size / 2;
    if (!in_screen_range(x, y, x + fwidth - 1, y + fheight - 1))
        return;
    
    uint16_t index;
    if (font->ascii_map != NULL)
    {
        const char *p = strchr(font->ascii_map, ch);
        if (p == NULL)
            return;
        index = (uint16_t)(p - font->ascii_map);
    }
    else
    {
        if (ch < 0x20 || ch > 0x7E)
            return;
        index = (uint16_t)(ch - ' ');
    }
    
    uint16_t bytes_per_row = (fwidth + 7) / 8;
    const uint8_t *model = font->ascii_model + index * fheight * bytes_per_row;
    st7789_draw_font(x, y, fwidth, fheight, model, color, bg_color);
}

static void st7789_write_chinese(uint16_t x, uint16_t y, char *ch, uint16_t color, uint16_t bg_color, const font_t *font)
{
    if (ch == NULL || font == NULL)
        return;

    uint16_t fheight = font->size, fwidth = font->size;
    if (!in_screen_range(x, y, x + fwidth - 1, y + fheight - 1))
        return;
    
    const font_chinese_t *c = font->chinese;
    for (; c->name != NULL; c++)
    {
        if (strcmp(c->name, ch) == 0)
            break;
    }
    if (c->name == NULL)
        return;
    
    st7789_draw_font(x, y, fwidth, fheight, c->model, color, bg_color);
}

static bool is_gb2312(char ch)
{
    return ((unsigned char)ch >= 0xA1 && (unsigned char)ch <= 0xF7);
}

//static int utf8_char_length(const char *str)
//{
//    if ((*str & 0x80) == 0) return 1; // 1 byte
//    if ((*str & 0xE0) == 0xC0) return 2; // 2 bytes
//    if ((*str & 0xF0) == 0xE0) return 3; // 3 bytes
//    if ((*str & 0xF8) == 0xF0) return 4; // 4 bytes
//    return -1; // Invalid UTF-8
//}

void st7789_write_string(uint16_t x, uint16_t y, char *str, uint16_t color, uint16_t bg_color, const font_t *font)
{
    while (*str)
    {
        // int len = utf8_char_length(*str);
        int len = is_gb2312(*str) ? 2 : 1;
        if (len <= 0)
        {
            str++;
            continue;
        }
        else if (len == 1)
        {
            st7789_write_ascii(x, y, *str, color, bg_color, font);
            str++;
            x += font->size / 2;
        }
        else
        {
            char ch[3]={0};
            strncpy(ch, str, 2);
            st7789_write_chinese(x, y, ch, color, bg_color, font);
            str += len;
            x += font->size;
        }
    }
}

void st7789_draw_image(uint16_t x, uint16_t y, const image_t *image)
{
    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT || 
        x + image->width - 1 >= ST7789_WIDTH || y + image->height + 1 >= ST7789_HEIGHT)
        return;
    
    st7789_set_range_and_prepare_gram(x, y, x + image->width - 1, y + image->height - 1); 
    st7789_write_rgam(image->width * image->height * 2,(uint8_t*)image->data,0);
 }

void DMA1_Stream4_IRQHandler(void)
{
    BaseType_t woken = pdFALSE;
    if (DMA_GetITStatus(DMA1_Stream4, DMA_IT_TCIF4) == SET)
    {
        DMA_ClearFlag(DMA1_Stream4, DMA_FLAG_TCIF4);
        xSemaphoreGiveFromISR(st7789_write_gram, &woken);
        portYIELD_FROM_ISR(woken);
    }
}
