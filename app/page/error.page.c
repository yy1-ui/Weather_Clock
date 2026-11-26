#include   "ui.h"
#include <string.h>  
#include "stm32f4xx.h"                  // Device header
#include  "image.h"
#include  "font.h"
void   error_page_display(char *str)
{
   ui_fill_color(0,0,239,319,0x0000);
   ui_draw_image(0,0,&image_error);
   uint16_t startx = 0;
    int len = strlen(str) * font20_maple_bold.size / 2;
    if (len < UI_WIDTH)
        startx = (UI_WIDTH - len + 1) / 2;
    ui_write_string(startx, 245, str, 0xF800, 0X0000, &font20_maple_bold);
}
