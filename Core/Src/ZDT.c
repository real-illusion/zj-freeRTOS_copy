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

/*		张大头初始化 (设备1)
ADD：填写张大头的地址（可以到张大头上面查阅本机器的地址）
enable:选择使能状态  （1：开启使能 2：关闭使能）
synergy：控制是否启用多机同步操作（00 表示不启用多机同步（01表示启用））
举例： ZDT_board_enable(1,1,0);
*/
void ZDT_board_enable(uint8_t ADD,uint8_t enable,uint8_t synergy)
{

//	命令格式：地址 + 0xF3 + 0xAB + 使能状态 + 多机同步标志 + 校验字节
//命令返回：地址 + 0xF3 + 命令状态 + 校验字节
//命令示例：发送 01 F3 AB 01 00 6B，正确返回 01 F3 02 6B，条件不满足返回 01 F3
//E2 6B，错误命令返回 01 00 EE 6B
//数据解析：控制电机使能发送 01 F3 AB 01 00 6B；不使能发送 01 F3 AB 00 00 6B
	char enable_buffer[6] =
	{
		ADD,            // 驱动器地址(0x01-0xF7，多机通信时需唯一)
		0xF3,           // 使能控制功能码(根据说明书6.3.3节，固定为0xF3)
		0xAB,           // 使能参数(0xAB: 使能电机并保持当前状态)
		enable,         // 使能状态
		synergy,    	// 多机同步标志
		0x6B            // 校验字节(固定值，或根据说明书6.2.1节计算)
	};
	usart_SendCmd(enable_buffer, 6);
	Delay_ms(50);  // 命令间隔
}
/**
  * 位置模式控制函数（步进电机精准定位）
  * @param ADD 驱动器地址(0x01-0xF7)，可在驱动器OLED菜单中查看（默认0x01）
  * @param turn 转向控制(0: CW正转，1: CCW反转)，需与驱动器菜单Dir参数匹配
  * @param Speed 目标速度(RPM)，范围0-5000，建议不超过1500以保证稳定性
  * @param acc 加速度，范围0 - 255
  * @param location 目标脉冲数，3200脉冲对应360°（1.8°电机+16细分）
  * @param synergy 多机同步标志(0: 单机，1: 同步组1)，需配合同步命令使用
  * 
  * 命令格式：
  *   地址 + 0xFD + 方向 + 速度低 + 速度高 + 加速度 + 脉冲低 + 脉冲次低 + 脉冲次高 + 脉冲高 + 模式 + 同步 + 校验
  * 
  * 命令示例：
  *   发送 01 FD 01 05 DC 00 00 00 7D 00 00 00 6B
  *   解析：
  *     01: 地址
  *     FD: 位置模式功能码
  *     01: CCW方向
  *     05 DC: 1500 RPM(0x05DC)
  *     00: 加速度档位0(无加减速)
  *     00 00 7D 00: 32000脉冲(0x00007D00)
  *     00: 相对位置模式
  *     00: 不同步
  *     6B: 校验字节
  * 
  * 脉冲数换算：
  *   1.8°电机+16细分 → 3200脉冲/圈
  *   例：转动5圈 → 3200×5=16000脉冲
  * 
  * 使用示例：控制1号电机逆时针转动2圈
  * 解析：
  *   ADD=0x01: 1号驱动器
  *   turn=1: CCW逆时针
  *   Speed=300: 300 RPM
  *   acc = 10: 加速度档位10
  *   location=3200×2=6400脉冲
  *   mode=1;绝对位置
  *   synergy=0: 单机模式
  * ZDT_location(0x01, 1, 300, 10, 6400,1, 0);
  */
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
/**
 * 速度模式控制函数（步进电机连续旋转控制）
 * @param ADD 驱动器地址(0x01-0xF7)，可在驱动器OLED菜单中查看（默认0x01）
 * @param turn 转向控制(0: CW正转，1: CCW反转)，需与驱动器菜单Dir参数匹配
 * @param Speed 目标速度(RPM)，范围0-5000，建议不超过1500以保证稳定性
 * @param accelerated_speed 加速度档位(0-255)，0表示无加减速，直接以设定速度运行
 * @param synergy 多机同步标志(0: 单机，1: 同步组1)，需配合同步命令ZDT_synergy使用
 * 
 * 命令格式：
 *   地址 + 0xF6 + 方向 + 速度低 + 速度高 + 加速度 + 同步标志 + 校验字节
 * 
 * 命令示例：
 *   发送 01 F6 01 05 DC 0A 00 6B
 *   解析：
 *     01: 地址
 *     F6: 速度模式功能码
 *     01: CCW方向
 *     05 DC: 1500 RPM(0x05DC)
 *     0A: 加速度档位10(0x0A)
 *     00: 不同步
 *     6B: 校验字节
 * 
 * 加速度计算：
 *   曲线加减速时间公式：t2 - t1 = (256 - acc) * 50(μs)，其中Vt2 = Vt1 + 1(RPM)
 *   例：acc=10时，每增加1RPM需要(256-10)*50μs=12.3ms
 * 使用示例：控制1号电机逆时针以1000RPM运行，加速度档位10
 * 解析：
 *   ADD=0x01: 1号驱动器
 *   turn=1: CCW逆时针
 *   Speed=1000: 1000 RPM
 *   accelerated_speed=10: 加速度档位10
 *   synergy=0: 单机模式
ZDT_Speed(0x01, 1, 1000, 10, 0);
 */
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
