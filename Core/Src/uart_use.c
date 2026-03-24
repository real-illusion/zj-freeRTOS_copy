#include "uart_use.h"
#include "cmsis_os.h"

#ifndef Delay_ms
#define Delay_ms(ms) vTaskDelay(pdMS_TO_TICKS(ms))
#endif

__IO char rxFrameFlag = 0;
__IO uint8_t rxCmd[FIFO_SIZE] = {0};
__IO uint8_t rxCount = 0;

void usart_SendCmd(char *cmd, uint8_t len)
{
    __IO uint8_t i = 0;

    for(i = 0; i < len; i++) { usart_SendByte(cmd[i]); }
}

void usart_SendByte(uint16_t data)
{
    __IO uint16_t t0 = 0;

    USART2->DR = (data & (uint16_t)0x01FF);

    while(!(USART2->SR & USART_SR_TXE))
    {
        ++t0;
        if(t0 > 8000)
        {
            return;
        }
    }
}

void usart_SendClearBuffer(char *clear_buffer)
{
    usart_SendCmd(clear_buffer, 4);
}

void uart_use_usart2_irq_handler(void)
{
    __IO uint16_t i = 0;

    if((USART2->SR & USART_SR_RXNE) != 0U)
    {
        fifo_enQueue((uint8_t)USART2->DR);
    }
    else if((USART2->SR & USART_SR_IDLE) != 0U)
    {
        USART2->SR;
        USART2->DR;

        rxCount = (uint8_t)fifo_queueLength();
        for(i = 0; i < rxCount; i++)
        {
            rxCmd[i] = (uint8_t)fifo_deQueue();
        }
        rxFrameFlag = 1;
    }
}

/* ZDT command and conversion helpers moved to ZDT.c */
