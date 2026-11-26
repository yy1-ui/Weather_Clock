#include "stm32f4xx.h"                  // Device header
#include  "ui.h"
#include  "image.h"
#include  "page.h"
#include  "font.h"
void  welcome_page_display(void)
{
      ui_fill_color(0,0,239,319,0x0000);
	ui_draw_image(30,10,&image_boluo);
	ui_write_string(96,212,"小宇",0xF800,0x0000,&font32);
	ui_write_string(72,241,"天气时钟",0x001F,0x0000,&font32);
	ui_write_string(61,278,"loading.....",0x07D0,0x0000,&font32);
}
