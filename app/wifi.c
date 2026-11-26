#include  <stdio.h>
#include "stm32f4xx.h"                  // Device header
#include  "esp_at.h"
#include   "page.h"
#include   "time_tick.h"
#include   "freertos.h"
#include   "task.h"
#include "app.h"
void  wifi_init(void)
{

 if (!esp_at_init())
    {
        printf("[AT] init failed\r\n");
        goto err;
    }
    printf("[AT] inited\r\n");
    
    if (!esp_at_wifi_init())
    {
        printf("[WIFI] init failed\r\n");
        goto err;
    }
    printf("[WIFI] inited\r\n");
    
    if (!esp_at_sntp_init())
    {
        printf("[SNTP] init failed\r\n");
        goto err;
    }
    printf("[SNTP] inited\r\n");
    return;
    err:error_page_display("wireless init failed");  
    while(1);
}


void wifi_wait_connect(void)
{
    esp_at_connect_wifi(WIFI_SSID, WIFI_PASSWD, NULL);   /* 失败不代表没在连，继续轮询 */

    for (uint32_t t = 0; t < 10*1000; t += 100)
    {   
	  vTaskDelay(pdMS_TO_TICKS(100));
        esp_wifi_info_t wifi = { 0 };
        if (esp_at_get_wifi_info(&wifi) && wifi.connected)
        {
            printf("[WIFI] connected SSID:%s CH:%d RSSI:%d\r\n",
                   wifi.ssid, wifi.channel, wifi.rssi);
            return;
        }
    }

    printf("[WIFI] timeout\r\n");
    error_page_display("wireless connect failed");
    while (1);
}
