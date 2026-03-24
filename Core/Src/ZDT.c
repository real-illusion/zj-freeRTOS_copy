#include "ZDT.h"
#include "cmsis_os.h"

#ifndef Delay_ms
#define Delay_ms(ms) vTaskDelay(pdMS_TO_TICKS(ms))
#endif

static void zdt_delay_us(uint32_t us)
{
    uint32_t loops = (SystemCoreClock / 5000000U) * us;
    while(loops--)
    {
        __NOP();
    }
}

void ZDT(void)
{
    board_init();
}

void AS_to_byte(uint16_t rpm, uint8_t *byte)
{
    *byte = (uint8_t)(rpm & 0xFFU);
}

void Speed_to_bytes(uint16_t rpm, uint8_t bytes[2])
{
    bytes[0] = (uint8_t)((rpm >> 8) & 0xFFU);
    bytes[1] = (uint8_t)(rpm & 0xFFU);
}

void location_to_four_bytes(uint32_t rpm, uint8_t bytes[4])
{
    bytes[0] = (uint8_t)((rpm >> 24) & 0xFFU);
    bytes[1] = (uint8_t)((rpm >> 16) & 0xFFU);
    bytes[2] = (uint8_t)((rpm >> 8) & 0xFFU);
    bytes[3] = (uint8_t)(rpm & 0xFFU);
}

void board_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin = MOTOR_Pin_S | MOTOR_Pin_D | MOTOR_Pin_E;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

void rotateToAngle(float angle)
{
    uint32_t i = 0;
    uint32_t totalSteps = 0;
    float abs_angle = (angle >= 0.0f) ? angle : -angle;

    if(angle > 0.0f)
    {
        HAL_GPIO_WritePin(MOTOR_PORT_D, MOTOR_Pin_D, GPIO_PIN_RESET);
    }
    else
    {
        HAL_GPIO_WritePin(MOTOR_PORT_D, MOTOR_Pin_D, GPIO_PIN_SET);
    }

    totalSteps = (uint32_t)(abs_angle * 200.0f / 360.0f);

    HAL_GPIO_WritePin(MOTOR_PORT_E, MOTOR_Pin_E, GPIO_PIN_RESET);

    for(i = 0; i < totalSteps; i++)
    {
        HAL_GPIO_WritePin(MOTOR_PORT_S, MOTOR_Pin_S, GPIO_PIN_SET);
        zdt_delay_us(10);
        HAL_GPIO_WritePin(MOTOR_PORT_S, MOTOR_Pin_S, GPIO_PIN_RESET);
        Delay_ms(2);
    }

    HAL_GPIO_WritePin(MOTOR_PORT_E, MOTOR_Pin_E, GPIO_PIN_SET);
}

void ZDT_board_enable(uint8_t ADD, uint8_t enable, uint8_t synergy)
{
    char enable_buffer[6] =
    {
        (char)ADD,
        (char)0xF3,
        (char)0xAB,
        (char)enable,
        (char)synergy,
        (char)0x6B
    };
    usart_SendCmd(enable_buffer, 6);
    Delay_ms(50);
}

void ZDT_location(uint8_t ADD, uint8_t turn, uint16_t Speed, uint8_t acc, int32_t location, uint8_t mode, uint8_t synergy)
{
    uint8_t speed_bytes[2] = {0};
    uint8_t location_bytes[4] = {0};
    uint32_t pulse = (location >= 0) ? (uint32_t)location : (uint32_t)(-location);

    Speed_to_bytes(Speed, speed_bytes);
    location_to_four_bytes(pulse, location_bytes);

    char location_buffer[13] =
    {
        (char)ADD,
        (char)0xFD,
        (char)turn,
        (char)speed_bytes[0],
        (char)speed_bytes[1],
        (char)acc,
        (char)location_bytes[0],
        (char)location_bytes[1],
        (char)location_bytes[2],
        (char)location_bytes[3],
        (char)mode,
        (char)synergy,
        (char)0x6B
    };

    usart_SendCmd(location_buffer, 13);
    Delay_ms(20);
}

void ZDT_Speed(uint8_t ADD, uint8_t turn, uint16_t Speed, uint16_t accelerated_speed, uint8_t synergy)
{
    uint8_t speed_bytes[2] = {0};
    uint8_t as_byte = 0;

    Speed_to_bytes(Speed, speed_bytes);
    AS_to_byte(accelerated_speed, &as_byte);

    char speed_buffer[8] =
    {
        (char)ADD,
        (char)0xF6,
        (char)turn,
        (char)speed_bytes[0],
        (char)speed_bytes[1],
        (char)as_byte,
        (char)synergy,
        (char)0x6B
    };

    usart_SendCmd(speed_buffer, 8);
    Delay_ms(50);
}

void ZDT_STOP(uint8_t ADD, uint8_t synergy)
{
    char stop_buffer[5] =
    {
        (char)ADD,
        (char)0xFE,
        (char)0x98,
        (char)synergy,
        (char)0x6B
    };

    usart_SendCmd(stop_buffer, 5);
    Delay_ms(50);
}

void ZDT_synergy(uint8_t ADD)
{
    char synergy_buffer[4] =
    {
        (char)ADD,
        (char)0xFF,
        (char)0x66,
        (char)0x6B
    };

    usart_SendCmd(synergy_buffer, 4);
    Delay_ms(50);
}

void ZDT_GO_BACK_Set(uint8_t ADD, uint8_t store)
{
    char back_buffer[5] =
    {
        (char)ADD,
        (char)0x93,
        (char)0x88,
        (char)store,
        (char)0x6B
    };

    usart_SendCmd(back_buffer, 5);
    Delay_ms(50);
}

void ZDT_GO_BACK_trigger(uint8_t ADD, uint8_t mode, uint8_t synergy)
{
    char back_buffer_trigger[5] =
    {
        (char)ADD,
        (char)0x9A,
        (char)mode,
        (char)synergy,
        (char)0x6B
    };

    usart_SendCmd(back_buffer_trigger, 5);
    Delay_ms(50);
}

void ZDT_GO_BACK_trigger_quit(uint8_t ADD)
{
    char back_buffer_trigger_quit[4] =
    {
        (char)ADD,
        (char)0x9C,
        (char)0x48,
        (char)0x6B
    };

    usart_SendCmd(back_buffer_trigger_quit, 4);
    Delay_ms(50);
}

void ZDT_clear(uint8_t ADD)
{
    char clear_buffer[4] =
    {
        (char)ADD,
        (char)0x0A,
        (char)0x6D,
        (char)0x6B
    };

    usart_SendCmd(clear_buffer, 4);
    Delay_ms(50);
}

void ZDT_Disable_protection(uint8_t ADD)
{
    char disable_protection_buffer[4] =
    {
        (char)ADD,
        (char)0x0E,
        (char)0x52,
        (char)0x6B
    };

    usart_SendCmd(disable_protection_buffer, 4);
    Delay_ms(50);
}

void Emm_V5_Read_Sys_Params(uint8_t addr, SysParams_t s)
{
    uint8_t i = 0;
    char cmd[16] = {0};

    cmd[i++] = (char)addr;

    switch(s)
    {
        case S_VER:  cmd[i++] = 0x1F; break;
        case S_RL:   cmd[i++] = 0x20; break;
        case S_PID:  cmd[i++] = 0x21; break;
        case S_VBUS: cmd[i++] = 0x24; break;
        case S_CPHA: cmd[i++] = 0x27; break;
        case S_ENCL: cmd[i++] = 0x31; break;
        case S_TPOS: cmd[i++] = 0x33; break;
        case S_VEL:  cmd[i++] = 0x35; break;
        case S_CPOS: cmd[i++] = 0x36; break;
        case S_PERR: cmd[i++] = 0x37; break;
        case S_FLAG: cmd[i++] = 0x3A; break;
        case S_ORG:  cmd[i++] = 0x3B; break;
        case S_Conf: cmd[i++] = 0x42; cmd[i++] = 0x6C; break;
        case S_State:cmd[i++] = 0x43; cmd[i++] = 0x7A; break;
        default: return;
    }

    cmd[i++] = 0x6B;
    usart_SendCmd(cmd, i);
}

void Emm_V5_Pos_Control(uint8_t addr, uint8_t dir, uint16_t vel, uint8_t acc, uint32_t clk, char raF, char snF)
{
    char cmd[16] = {0};

    cmd[0]  = (char)addr;
    cmd[1]  = (char)0xFD;
    cmd[2]  = (char)dir;
    cmd[3]  = (char)(vel >> 8);
    cmd[4]  = (char)(vel >> 0);
    cmd[5]  = (char)acc;
    cmd[6]  = (char)(clk >> 24);
    cmd[7]  = (char)(clk >> 16);
    cmd[8]  = (char)(clk >> 8);
    cmd[9]  = (char)(clk >> 0);
    cmd[10] = raF;
    cmd[11] = snF;
    cmd[12] = (char)0x6B;

    usart_SendCmd(cmd, 13);
}

void ZTD_move_X_Y(int32_t location_X, int32_t location_Y)
{
    Delay_ms(10);
    if(location_X >= 0)
    {
        ZDT_location(0x01, 1, 3, 0, location_X, 1, 0);
    }
    else
    {
        ZDT_location(0x01, 0, 3, 0, -location_X, 1, 0);
    }

    Delay_ms(10);
    if(location_Y >= 0)
    {
        ZDT_location(0x02, 0, 3, 0, location_Y, 1, 0);
    }
    else
    {
        ZDT_location(0x02, 1, 3, 0, -location_Y, 1, 0);
    }
}

void Diagonal_Line_Motion_Absolute(uint8_t addrX, uint8_t addrY,
                                   uint16_t vel, uint8_t acc,
                                   float targetX, float targetY,
                                   float currentX, float currentY,
                                   uint8_t snF)
{
    const float pulsePerUnit = 1.0f;
    float deltaX = targetX - currentX;
    float deltaY = targetY - currentY;
    float absX = (deltaX >= 0.0f) ? deltaX : -deltaX;
    float absY = (deltaY >= 0.0f) ? deltaY : -deltaY;
    uint8_t dirX = (deltaX >= 0.0f) ? 1U : 0U;
    uint8_t dirY = (deltaY >= 0.0f) ? 0U : 1U;
    uint32_t clkX = (uint32_t)(absX * pulsePerUnit);
    uint32_t clkY = (uint32_t)(absY * pulsePerUnit);
    uint32_t maxClk = (clkX > clkY) ? clkX : clkY;

    if(vel > 5000U || acc > 255U)
    {
        return;
    }

    if(clkX == 0U || clkY == 0U)
    {
        if(clkX > 0U)
        {
            ZDT_location(addrX, dirX, vel, acc, (int32_t)clkX, 1, snF);
        }
        if(clkY > 0U)
        {
            ZDT_location(addrY, dirY, vel, acc, (int32_t)clkY, 1, snF);
        }
        ZDT_synergy(0);
        return;
    }

    float velX_f = ((float)vel * (float)clkX) / (float)maxClk;
    float velY_f = ((float)vel * (float)clkY) / (float)maxClk;
    uint16_t velX = (velX_f < 1.0f) ? 1U : (uint16_t)velX_f;
    uint16_t velY = (velY_f < 1.0f) ? 1U : (uint16_t)velY_f;

    ZDT_location(addrX, dirX, velX, acc, (int32_t)(targetX * pulsePerUnit), 1, snF);
    ZDT_location(addrY, dirY, velY, acc, (int32_t)(targetY * pulsePerUnit), 1, snF);
    ZDT_synergy(0);
}
