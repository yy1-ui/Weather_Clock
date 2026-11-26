#include <stdint.h>
#include <stdio.h>
#include  "bord.h"
#include  "page.h"
#include  "app.h"
#include  "freertos.h"
#include  "task.h"
#include  "ui.h"
#include  "workqueue.h"
void main_init()
{
    bord_init();
	
    ui_init();
    welcome_page_display();
    
    wifi_init();
    wifi_page_display();
    wifi_wait_connect();
    
    app_init();
    main_page_display();
    
    vTaskDelete(NULL);

}	

int main(void)
{
    bord_lowlevel_init();
	work_queue_init();
    xTaskCreate(main_init,"init",1024,NULL,9,NULL);
    
    vTaskStartScheduler();
    while (1)
    {
       ;
    }
}
