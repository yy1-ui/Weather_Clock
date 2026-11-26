#ifndef  __WORK_QUEUE_H__
#define  __WORK_QUEUE_H__

typedef  void(*work_queue_t)(void*param );

void  work_queue_init();
void  work_queue_run(work_queue_t work,void *param);

#endif
