#include  <stdint.h>
#include  <string.h>
#include  "freertos.h"
#include  "queue.h"
#include  "task.h"
#include  "st7789.h"
#include  "ui.h"
#include  "image.h"
#include  "font.h"

#pragma anon_unions
typedef enum
{
   UI_ACTION_FILL_COLOUR,
   UI_ACTION_WRITE_STRING,
   UI_ACTION_DRAW_IMAGE,
   
}action_t;

typedef struct
{
   action_t action;
   
    union
    {
        struct
	  {
	   uint16_t x; 
	   uint16_t y; 
	   uint16_t width;
	   uint16_t height;
	   uint16_t color;
	  }fill_colour;
	  
	  struct
	  {
	   uint16_t x;
	   uint16_t y;
	  const char *str;
	   uint16_t color;
	   uint16_t bg_color;
	   const font_t *font;
	  }write_string;
	  
	  struct
	  {
	  uint16_t x; 
	  uint16_t y;
	  const image_t *image;
	  }draw_image;	  
  };	    
 
}ui_message_t;
static  QueueHandle_t  ui_queue;

static void ui_func()
{
 ui_message_t ui_msg;
	st7789_init();
	while(1)
	{
	
	xQueueReceive(ui_queue,&ui_msg,portMAX_DELAY);
	 switch(ui_msg.action)
	 { 		 
		 case	UI_ACTION_FILL_COLOUR:
			 st7789_fill_color(ui_msg.fill_colour.x,ui_msg.fill_colour.y,
		                         ui_msg.fill_colour.width,ui_msg.fill_colour.height,
		                         ui_msg.fill_colour.color);
		 break;
             case	UI_ACTION_WRITE_STRING:
			 st7789_write_string(ui_msg.write_string.x,ui_msg.write_string.y,
		                           (void*)ui_msg.write_string.str,ui_msg.write_string.color,
		                           ui_msg.write_string.bg_color,ui_msg.write_string.font);
		      vPortFree((void*)ui_msg.write_string.str);
		 break;
             case	UI_ACTION_DRAW_IMAGE:
                   st7789_draw_image(ui_msg.draw_image.x,ui_msg.draw_image.y,ui_msg.draw_image.image);
		 break;
             default:
			 printf("Unknown Fuction  %d\n",ui_msg.action);
			 break;		 
	}
	}		

}	
void ui_init(void)
{  
  ui_queue=xQueueCreate(16,sizeof(ui_message_t));
  configASSERT(ui_queue);	
  xTaskCreate(ui_func,"ui",2048,NULL,8,NULL);
}	
void ui_fill_color(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
  ui_message_t  ui_msg;
  ui_msg.action=UI_ACTION_FILL_COLOUR;
  ui_msg.fill_colour.x=x;
  ui_msg.fill_colour.y=y;
  ui_msg.fill_colour.width=width;
  ui_msg.fill_colour.height=height;
  ui_msg.fill_colour.color=color;
	
  xQueueSend(ui_queue,&ui_msg,0);
	

}	
void ui_write_string(uint16_t x, uint16_t y, char *str, uint16_t color, uint16_t bg_color, const font_t *font)
{   
    char*ptr=pvPortMalloc(strlen(str)+1);	
	if(ptr==NULL)
	{
	   printf("ui write string malloc failed %s\n",str);
	}
    strcpy(ptr,str);	
     ui_message_t  ui_msg;
  ui_msg.action=UI_ACTION_WRITE_STRING;
  ui_msg.write_string.x=x;
  ui_msg.write_string.y=y;
  ui_msg.write_string.str=ptr;
  ui_msg.write_string.color=color;
  ui_msg.write_string.bg_color=bg_color;
  ui_msg.write_string.font=font;
	
  xQueueSend(ui_queue,&ui_msg,0);
  

}	
void ui_draw_image(uint16_t x, uint16_t y, const image_t *image)
{
   ui_message_t  ui_msg;
   ui_msg.action=UI_ACTION_DRAW_IMAGE;
   ui_msg.draw_image.x=x;
   ui_msg.draw_image.y=y;
   ui_msg.draw_image.image=image;
   xQueueSend(ui_queue,&ui_msg,0);	
}
