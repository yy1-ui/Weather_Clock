#include  <stdint.h>
#include  <string.h>
#include  "page.h"
#include  "ui.h"
#include  "app.h"
#include "stm32f4xx.h"                  // Device header

void  wifi_page_display(void)
{  
	static  char*ssid=WIFI_SSID;
	uint16_t ssid_startx=0;
	int ssid_len = strlen(ssid) * (font32.size)/2;
		if(ssid_len<UI_WIDTH)
			ssid_startx=(UI_WIDTH-ssid_len+1)/2;
  ui_fill_color(0,0,239,319,0x0000);
   ui_draw_image(0,0,&image_wifi);
   ui_write_string(80,210,"Á¬½ÓÖÐ",0xF800,0x0000,&font32);
   ui_write_string(ssid_startx,260,ssid,0xF800,0x0000,&font32);

}
