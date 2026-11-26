#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "stm32f4xx.h"
#include "usart.h"
#include  "bord.h"
#include  "freertos.h"
#include  "semphr.h"

static usart_received_func_t received_func;
   SemaphoreHandle_t   usart_write_semaphr;
   


void usart_init(void)
{    usart_write_semaphr=xSemaphoreCreateBinary();
    USART_InitTypeDef USART_InitStructure;
    USART_StructInit(&USART_InitStructure);

    USART_InitStructure.USART_BaudRate = 115200u;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_USART1);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);
    
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_10;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_Init(USART1, &USART_InitStructure);
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    USART_DMACmd(USART1,USART_DMAReq_Tx,ENABLE);
    USART_Cmd(USART1, ENABLE);
    
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
     
   NVIC_InitStructure.NVIC_IRQChannel=DMA2_Stream7_IRQn;
   NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;
   NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=5;
   NVIC_InitStructure.NVIC_IRQChannelSubPriority=0;
   NVIC_Init(&NVIC_InitStructure);
}

void usart_write(const char str[])
{  
   uint32_t length = strlen(str);
do{	
     uint32_t  check_size= length>65535? 65535: length;
	DMA_InitTypeDef   DMA_InitStructure;
   DMA_StructInit(&DMA_InitStructure);
   DMA_InitStructure.DMA_BufferSize=check_size;
   DMA_InitStructure.DMA_Channel=DMA_Channel_0;
   DMA_InitStructure.DMA_DIR=DMA_DIR_MemoryToPeripheral;
   DMA_InitStructure.DMA_Memory0BaseAddr=(uint32_t)str;
   DMA_InitStructure.DMA_FIFOMode=DMA_FIFOMode_Disable;	
   DMA_InitStructure.DMA_MemoryDataSize=DMA_MemoryDataSize_Byte;
   DMA_InitStructure.DMA_MemoryInc=DMA_MemoryInc_Enable;
   DMA_InitStructure.DMA_Mode=DMA_Mode_Normal;
   DMA_InitStructure.DMA_PeripheralBaseAddr=(uint32_t)(&(USART1->DR));
   DMA_InitStructure.DMA_PeripheralDataSize=DMA_PeripheralDataSize_Byte;
   DMA_InitStructure.DMA_PeripheralInc=DMA_PeripheralInc_Disable;
   DMA_InitStructure.DMA_Priority=DMA_Priority_Medium;
   DMA_ITConfig(DMA2_Stream7,DMA_IT_TC,ENABLE);	
   DMA_Cmd(DMA2_Stream7,ENABLE);
  xSemaphoreTake(usart_write_semaphr, portMAX_DELAY);
   length=length-check_size;
   str=str+check_size;	
   if(length>0)	
   str+=check_size;
}while(length);

  while(USART_GetFlagStatus(USART1,USART_FLAG_TC)==RESET);
  USART_ClearFlag(USART1,USART_FLAG_TC);
}  

void usart_received_register(usart_received_func_t func)
{
    received_func = func;
}

void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        if (received_func != NULL)
        {
            uint8_t data = USART_ReceiveData(USART1);
            received_func(data);
        }
        
        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }
}

void DMA2_Stream7_IRQHandler()
{
   if(DMA_GetITStatus(DMA2_Stream7,DMA_IT_TCIF7)==SET)
   {
     BaseType_t  pxHigherPriorityTaskWoken;
    xSemaphoreGiveFromISR(usart_write_semaphr,&pxHigherPriorityTaskWoken);   
    portYIELD_FROM_ISR(pxHigherPriorityTaskWoken);
    DMA_ClearITPendingBit(DMA2_Stream7,DMA_IT_TCIF7);
   }
}
