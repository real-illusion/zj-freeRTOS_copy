#ifndef __ZDT_FIFO_H__
#define __ZDT_FIFO_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define FIFO_SIZE 256

typedef struct {
    uint16_t buffer[FIFO_SIZE];
    __IO uint16_t ptrWrite;
    __IO uint16_t ptrRead;
} FIFO_t;

extern __IO FIFO_t rxFIFO;

void fifo_initQueue(void);
void fifo_enQueue(uint16_t data);
uint16_t fifo_deQueue(void);
char fifo_isEmpty(void);
uint16_t fifo_queueLength(void);

#ifdef __cplusplus
}
#endif

#endif /* __ZDT_FIFO_H__ */
