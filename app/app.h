#ifndef __APP_H__
#define __APP_H__

#include "secrets.h"

#define APP_VERSION "v1.0"
void wifi_init(void);
void wifi_wait_connect(void);

void app_init(void);



#endif /* __APP_H__ */
