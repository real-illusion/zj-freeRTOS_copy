#ifndef __UART_USE_H__
#define __UART_USE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "ZDT_fifo.h"

extern __IO char rxFrameFlag;
extern __IO uint8_t rxCmd[FIFO_SIZE];
extern __IO uint8_t rxCount;

void usart_SendCmd(char *cmd, uint8_t len);
void usart_SendByte(uint16_t data);
void usart_SendClearBuffer(char *clear_buffer);
void UART_Printf(const char *format, ...);
void uart_use_usart2_irq_handler(void);
void RTOS_Monitoring_Task_temp(void *pvParameters);

#ifdef __cplusplus
}
#endif

#endif /* __UART_USE_H__ */
