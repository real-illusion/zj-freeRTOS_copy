#include "uart_use.h"
#include "cmsis_os.h"
#include "gpio.h"
#include "usart.h"
#include "dma.h"

//------------------- uart printf -------------------
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
//------------------- uart printf -------------------

//----------------------------------------串口底层发送函数----------------------------------------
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

void usart_SendByte(uint16_t data)		//字节发送   //串口2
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

void usart_SendClearBuffer(char *clear_buffer)	//字符串发送
{
    usart_SendCmd(clear_buffer, 4);
}

void uart_use_usart2_irq_handler(void)		//串口二中断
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


//----------------------------------------串口底层发送函数----------------------------------------

static char uart_tx_buffer[512];    // 串口发送缓冲区
void UART_Printf(const char *format, ...) {
    // 等待DMA完成
    while(__HAL_DMA_GET_COUNTER(&hdma_usart1_tx) > 0) {
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    va_list args;
    va_start(args, format);
    int len = vsnprintf(uart_tx_buffer, sizeof(uart_tx_buffer) - 1, format, args);
    va_end(args);
    
    if(len > 0) {
        HAL_UART_Transmit_DMA(&huart1, (uint8_t *)uart_tx_buffer, len);
    }
}



// --------------RTOS_Monitoring_Task task-----------
// Monitoring task to print heap size information
//串口为：串口1
//PA9----TX
//PA10---RX 111
 //解释：代码太长，放在RTOS中不太好看，所以放在此文件中
void RTOS_Monitoring_Task_temp(void *pvParameters)	// RTOS_Monitoring_Task任务的临时存放处
{ 
    static uint32_t last_heap_free = 0; // Stores the last heap free size for calculating memory changes
    static uint32_t monitor_counter = 0; // Monitoring counter to track task execution cycles
    static uint8_t initialized = 0;// Initialization flag to ensure proper first-time setup
    
    // Minimum stack remaining in current monitoring period
    // Initialized to maximum value 0xFFFFFFFF for comparison
    static UBaseType_t min_stack_this_period = 0xFFFFFFFF;
    
    // First run initialization
    if(!initialized) {
        last_heap_free = xPortGetFreeHeapSize();
        initialized = 1;
    }
    
	while(1) 
	{
    monitor_counter++;
    
    uint32_t heap_free = xPortGetFreeHeapSize();
    uint32_t heap_min = xPortGetMinimumEverFreeHeapSize();
    UBaseType_t task_count = uxTaskGetNumberOfTasks();
    
    // Obtain the current task stack high watermark mark
    TaskHandle_t current_task = xTaskGetCurrentTaskHandle();
    UBaseType_t stack_mark = uxTaskGetStackHighWaterMark(current_task);
    
    // Minimum stack value within the update period (only when the current task stack is lower than the recorded value)
    if(stack_mark < min_stack_this_period) {
        min_stack_this_period = stack_mark;
    }
    UBaseType_t min_stack_remaining = stack_mark; // Use the current task stack as the minimum value
    uint8_t low_stack_tasks = (stack_mark < 50) ? 1 : 0;
    
    // Calculate memory changes 
    int32_t heap_change = (int32_t)heap_free - (int32_t)last_heap_free;
    uint32_t heap_change_abs = (heap_change > 0) ? heap_change : -heap_change;
    
    // Determine whether to print
    uint8_t should_print = (monitor_counter % 10 == 0) || (heap_change_abs > 500) || (stack_mark < 50);
    
    // Print memory information
    if(should_print) {
        char condition_info[20] = "";
        if(monitor_counter % 10 == 0) strcpy(condition_info, "[Condition 1 ]");
        else if(heap_change_abs > 500) strcpy(condition_info, "[Condition 2 ]");
        else if(stack_mark < 50) strcpy(condition_info, "[Condition 3 ]");
        
        UART_Printf("%s [%lu] H=%lu(%+ld) T=%d Smin=%u Slow=%u PeriodMin=%u\r\n",
                    condition_info, monitor_counter, heap_free, heap_change,
                    task_count, min_stack_remaining, low_stack_tasks, min_stack_this_period);
        
        // Condition 1 triggers: reset the period counter
        if(monitor_counter % 10 == 0) {
            monitor_counter = 0;
            min_stack_this_period = 0xFFFFFFFF;
        }
    } else {
        UART_Printf("System OK:[%lu] H=%lu T=%d Smin=%u Slow=%u\r\n",
                    monitor_counter, heap_free, task_count, min_stack_remaining, low_stack_tasks);
    }
    
    last_heap_free = heap_free;
    vTaskDelay(pdMS_TO_TICKS(5000)); // Ensure there is sufficient delay
	}
}
// --------------RTOS_Monitoring_Task task-----------





























