#ifndef __SHT30_H__
#define __SHT30_H__

#include <stdbool.h>
#include <stdint.h>

/* 7-bit address: ADDR pin to VSS/GND -> 0x44, to VDD -> 0x45 */
#define SHT30_ADDR7     0x44
#define SHT30_ADDR8     (SHT30_ADDR7 << 1)      /* 0x88 write, 0x89 read */

bool    sht30_init(void);
bool    sht30_start_measurement(void);
void    sht30_wait_for_measurement(void);
/* return: 0 = ok, 1 = temperature CRC error,
 *         2 = humidity CRC error, 3 = bus NACK / timeout */
bool sht30_read_measurement(float *temperature, float *humidity);

#endif /* __SHT30_H__ */
