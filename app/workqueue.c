#include  <stdint.h>
#include  "freertos.h"
#include  "task.h"
#include  "queue.h"
#include  "workqueue.h"

typedef struct
{
   work_queue_t work;
   void*param;
}work_message_t;	

QueueHandle_t  work_queue;
static void work_queue_fuction()
{
   while(1)
   {
	  work_message_t msg;  
     xQueueReceive(work_queue,&msg,portMAX_DELAY);
      msg.work(msg.param);
   }	   

}	

void  work_queue_init()
{ 
  work_queue= xQueueCreate(16,sizeof(work_message_t));
  configASSERT(work_queue);	
  xTaskCreate(work_queue_fuction,"work",1024,NULL,10,NULL);
}
void  work_queue_run(work_queue_t work,void *param)
{
    configASSERT(work_queue);
	work_message_t msg={ work,param};
    xQueueSend(work_queue,&msg,portMAX_DELAY);

}	



