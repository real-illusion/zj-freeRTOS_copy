#ifndef __ZDT_H__
#define __ZDT_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "uart_use.h"

typedef enum
{
    S_VER = 0,
    S_RL,
    S_PID,
    S_VBUS,
    S_CPHA,
    S_ENCL,
    S_TPOS,
    S_VEL,
    S_CPOS,
    S_PERR,
    S_FLAG,
    S_ORG,
    S_Conf,
    S_State
} SysParams_t;

#define MOTOR_PORT_E GPIOB
#define MOTOR_Pin_E  GPIO_PIN_15

#define MOTOR_PORT_D GPIOB
#define MOTOR_Pin_D  GPIO_PIN_14

#define MOTOR_PORT_S GPIOB
#define MOTOR_Pin_S  GPIO_PIN_13

void ZDT(void);

void AS_to_byte(uint16_t rpm, uint8_t *byte);
void Speed_to_bytes(uint16_t rpm, uint8_t bytes[2]);
void location_to_four_bytes(uint32_t rpm, uint8_t bytes[4]);

void board_init(void);
void rotateToAngle(float angle);

void ZDT_board_enable(uint8_t ADD, uint8_t enable, uint8_t synergy);
void ZDT_location(uint8_t ADD, uint8_t turn, uint16_t Speed, uint8_t acc, int32_t location, uint8_t mode, uint8_t synergy);
void ZDT_Speed(uint8_t ADD, uint8_t turn, uint16_t Speed, uint16_t accelerated_speed, uint8_t synergy);
void ZDT_STOP(uint8_t ADD, uint8_t synergy);
void ZDT_synergy(uint8_t ADD);
void ZDT_GO_BACK_Set(uint8_t ADD, uint8_t store);
void ZDT_GO_BACK_trigger(uint8_t ADD, uint8_t mode, uint8_t synergy);
void ZDT_GO_BACK_trigger_quit(uint8_t ADD);
void ZDT_clear(uint8_t ADD);
void ZDT_Disable_protection(uint8_t ADD);

void Emm_V5_Read_Sys_Params(uint8_t addr, SysParams_t s);
void Emm_V5_Pos_Control(uint8_t addr, uint8_t dir, uint16_t vel, uint8_t acc, uint32_t clk, char raF, char snF);

void ZTD_move_X_Y(int32_t location_X, int32_t location_Y);
void Diagonal_Line_Motion_Absolute(uint8_t addrX, uint8_t addrY,
                                   uint16_t vel, uint8_t acc,
                                   float targetX, float targetY,
                                   float currentX, float currentY,
                                   uint8_t snF);

#ifdef __cplusplus
}
#endif

#endif /* __ZDT_H__ */
