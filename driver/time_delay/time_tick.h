#ifndef __TIME_TICK_H__
#define __TIME_TICK_H__

#include <stdint.h>

typedef   void(*time_periodic_callback_t)(void);
void time_delay_init(void);
uint64_t time_now(void);
uint64_t time_get_us(void);
uint64_t time_get_ms(void);
void time_delay_us(uint32_t us);
void time_delay_ms(uint32_t ms);
void time_register_periodic_callback(time_periodic_callback_t callback);

#endif /* __TIME_DELAY_H__ */
