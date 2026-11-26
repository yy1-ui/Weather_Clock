#include <stdbool.h>
#include <stdint.h>
#include "stm32f4xx.h"
#include "time_tick.h"
#include "SHT30.h"
#include  "bord.h"
#include "freertos.h"
#include  "task.h"
/* ---- bus wiring: SCL = PB8, SDA = PB7, both AF4 open drain ---- */
#define SHT30_I2C           I2C1
#define SHT30_I2C_CLK       RCC_APB1Periph_I2C1
#define SHT30_GPIO          GPIOB
#define SHT30_GPIO_CLK      RCC_AHB1Periph_GPIOB
#define SHT30_SCL_PIN       GPIO_Pin_8
#define SHT30_SDA_PIN       GPIO_Pin_7
#define SHT30_SCL_SRC       GPIO_PinSource8
#define SHT30_SDA_SRC       GPIO_PinSource7

/* medium repeatability, clock stretching disabled (datasheet Table 8) */
#define SHT30_CMD_MEAS      0x240B
#define SHT30_MEAS_MS       10      /* tMEAS max 6 ms */
#define SHT30_PU_MS         10      /* tPU max 1 ms */

/* Waits for one I2C event, 1 ms timeout. NOTE: it returns from the
 * calling function on timeout, so it may only be used in bool functions. */
#define I2C_CHECK_EVENT(EVENT) \
	do { \
		uint32_t timeout = 100000; \
		while (!I2C_CheckEvent(SHT30_I2C, EVENT) && timeout > 0) { \
		 vTaskDelay(pdMS_TO_TICKS(1));  \
			timeout -= 1000; \
		} \
		if (timeout == 0) \
			return false; \
	} while (0)

static bool sht30_bus_init(void);
static bool sht30_probe(void);
static bool sht30_write_cmd(uint16_t cmd);
static bool sht30_read(uint8_t *data, uint16_t length);
//static uint8_t sht30_crc8(const uint8_t *data, uint8_t len);

/* ---- bus layer ---- */

static bool sht30_bus_init(void)
{
	GPIO_InitTypeDef gpio;
	I2C_InitTypeDef i2c;

	RCC_APB1PeriphClockCmd(SHT30_I2C_CLK, ENABLE);
	RCC_AHB1PeriphClockCmd(SHT30_GPIO_CLK, ENABLE);

	GPIO_StructInit(&gpio);
	gpio.GPIO_Mode  = GPIO_Mode_AF;
	gpio.GPIO_OType = GPIO_OType_OD;
	gpio.GPIO_PuPd  = GPIO_PuPd_UP;
	gpio.GPIO_Speed = GPIO_High_Speed;
	gpio.GPIO_Pin   = SHT30_SCL_PIN | SHT30_SDA_PIN;
	GPIO_Init(SHT30_GPIO, &gpio);

	GPIO_PinAFConfig(SHT30_GPIO, SHT30_SCL_SRC, GPIO_AF_I2C1);
	GPIO_PinAFConfig(SHT30_GPIO, SHT30_SDA_SRC, GPIO_AF_I2C1);

	I2C_StructInit(&i2c);
	i2c.I2C_Ack                 = I2C_Ack_Enable;
	i2c.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
	i2c.I2C_ClockSpeed          = 100000;
	i2c.I2C_DutyCycle           = I2C_DutyCycle_2;
	i2c.I2C_Mode                = I2C_Mode_I2C;
	i2c.I2C_OwnAddress1         = 0x00;
	I2C_Init(SHT30_I2C, &i2c);
	I2C_Cmd(SHT30_I2C, ENABLE);
	return true;
}

/* Returns true when the sensor acknowledges its address. */
static bool sht30_probe(void)                       //检测是否与设备建立通信
{

	I2C_GenerateSTART(SHT30_I2C, ENABLE);
	while (!I2C_CheckEvent(SHT30_I2C, I2C_EVENT_MASTER_MODE_SELECT))
	{    volatile uint32_t timeout = 50000;
		if (--timeout == 0)
			return false;
	}
	
	I2C_Send7bitAddress(SHT30_I2C, SHT30_ADDR8, I2C_Direction_Transmitter);
	while (!I2C_CheckEvent(SHT30_I2C, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)) 
	{  uint32_t	timeout = 50000;
		if (--timeout == 0) {
			I2C_ClearFlag(SHT30_I2C, I2C_FLAG_AF);	/* NACK leaves AF set */
			I2C_GenerateSTOP(SHT30_I2C, ENABLE);
			return false;
		}
	}

	I2C_GenerateSTOP(SHT30_I2C, ENABLE);
	return true;
}

/* 16-bit command, no data byte follows. */
static bool sht30_write_cmd(uint16_t cmd)
{
	I2C_AcknowledgeConfig(SHT30_I2C, ENABLE);
	I2C_GenerateSTART(SHT30_I2C, ENABLE);
	I2C_CHECK_EVENT(I2C_EVENT_MASTER_MODE_SELECT);
	I2C_Send7bitAddress(SHT30_I2C, SHT30_ADDR8, I2C_Direction_Transmitter);
	I2C_CHECK_EVENT(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED);
	I2C_SendData(SHT30_I2C, (uint8_t)(cmd >> 8));
	I2C_CHECK_EVENT(I2C_EVENT_MASTER_BYTE_TRANSMITTING);
	I2C_SendData(SHT30_I2C, (uint8_t)(cmd & 0xFF));
	I2C_CHECK_EVENT(I2C_EVENT_MASTER_BYTE_TRANSMITTED);
	I2C_GenerateSTOP(SHT30_I2C, ENABLE);
	return true;
}

/* Bare read: read header, then length bytes. No register address. */
static bool sht30_read(uint8_t *data, uint16_t length)
{
	uint16_t i;

	I2C_AcknowledgeConfig(SHT30_I2C, ENABLE);
	I2C_GenerateSTART(SHT30_I2C, ENABLE);
	I2C_CHECK_EVENT(I2C_EVENT_MASTER_MODE_SELECT);
	I2C_Send7bitAddress(SHT30_I2C, SHT30_ADDR8, I2C_Direction_Receiver);
	I2C_CHECK_EVENT(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED);

	for (i = 0; i < length; i++) {
		if (i == length - 1) {		/* last byte: NACK + STOP before RxNE */
			I2C_AcknowledgeConfig(SHT30_I2C, DISABLE);
			I2C_GenerateSTOP(SHT30_I2C, ENABLE);
		}
		I2C_CHECK_EVENT(I2C_EVENT_MASTER_BYTE_RECEIVED);
		data[i] = I2C_ReceiveData(SHT30_I2C);
	}
	I2C_AcknowledgeConfig(SHT30_I2C, ENABLE);
	return true;
}

/* CRC-8: poly 0x31, init 0xFF, no reflect, no final xor.
 * Covers the two data bytes in front of each checksum byte.
 * Self test: crc8({0xBE,0xEF}) == 0x92. */
//static uint8_t sht30_crc8(const uint8_t *data, uint8_t len)
//{
//	uint8_t crc = 0xFF;
//	uint8_t i;

//	while (len--) {
//		crc ^= *data++;
//		for (i = 0; i < 8; i++)
//			crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
//	}
//	return crc;
//}

/* ---- sensor layer ---- */

bool sht30_init(void)
{
	sht30_bus_init();
  vTaskDelay(pdMS_TO_TICKS(SHT30_PU_MS));             //上电后需至少等待1ms才能进入正常空闲状态 为了保证正常多等10ms
	return sht30_probe();
}

bool sht30_start_measurement(void)
{
	return sht30_write_cmd(SHT30_CMD_MEAS);
}

void sht30_wait_for_measurement(void)
{
	vTaskDelay(pdMS_TO_TICKS(SHT30_MEAS_MS ));
}

bool sht30_read_measurement(float *temperature, float *humidity)
{
	uint8_t buf[6];
	uint16_t raw_t;
	uint16_t raw_rh;

	/* buf = [T_MSB T_LSB T_CRC RH_MSB RH_LSB RH_CRC] */
	if(!sht30_read(buf, 6))
	   return  false;
//		return 3;

//	if (sht30_crc8(&buf[0], 2) != buf[2])
//		return 1;
//	if (sht30_crc8(&buf[3], 2) != buf[5])
//		return 2;

	raw_t  = (uint16_t)(((uint16_t)buf[0] << 8) | buf[1]);
	raw_rh = (uint16_t)(((uint16_t)buf[3] << 8) | buf[4]);

	*temperature = -45.0f + 175.0f * (float)raw_t  / 65535.0f;
	*humidity    =          100.0f * (float)raw_rh / 65535.0f;
	return  true;
}
