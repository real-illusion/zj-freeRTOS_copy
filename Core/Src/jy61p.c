#include "jy61p.h"
#include <math.h>

#define JY61p_R_SDA()     HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_11)  // 读取SDA引脚状态，返回0或1

uint8_t JY61p_AngleData[9];// 8位角度原始数据 1位完成位

void delay_3us(void)
{
    uint32_t sysclk_freq = HAL_RCC_GetHCLKFreq();
    
    // 计算1微秒对应的CPU周期数
    uint32_t cycles = (sysclk_freq / 1000000) * 1;
    
    __IO uint32_t i;
    for (i = 0; i < cycles; i++) {
        __NOP();  // 空指令消耗CPU周期
    }
}
// 初始化 PA3 为输出模式
void JY61p_IIC_SDA_Init_Output(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    // 1. 使能 GPIOA 时钟（必须！否则 GPIO 无法工作）
    __HAL_RCC_GPIOB_CLK_ENABLE();
    
    // 2. 配置引脚
    GPIO_InitStruct.Pin = GPIO_PIN_11;                // PA11 引脚
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;      // 推挽输出（若需开漏，用 GPIO_MODE_OUTPUT_OD）
    GPIO_InitStruct.Pull = GPIO_NOPULL;              // 无上拉下拉，可根据需求改 GPIO_PULLUP/GPIO_PULLDOWN
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;     // 低速，可改 HIGH/VERY_HIGH 等
    
    // 3. 应用配置
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}
// 初始化 PA11 为输入模式
void JY61p_IIC_SDA_Init_Input(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    // 1. 使能 GPIOA 时钟
    __HAL_RCC_GPIOB_CLK_ENABLE();
    
    // 2. 配置引脚
    GPIO_InitStruct.Pin = GPIO_PIN_11;                // PA11 引脚
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;          // 输入模式
    GPIO_InitStruct.Pull = GPIO_PULLUP;              // 上拉，可改 GPIO_PULLDOWN/GPIO_NOPULL
    // 3. 应用配置
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

/**
  * 函    数：jy61p写SCL高低电平
  * 参    数：要写入SCL的电平值，范围：0/1
  * 返 回 值：无
  * 说    明：当上层函数需要写SCL时，此函数会被调用
  *           用户需要根据参数传入的值，将SCL置为高电平或者低电平
  *           当参数传入0时，置SCL为低电平，当参数传入1时，置SCL为高电平
  */
void JY61p_W_SCL(uint8_t BitValue)
{
	/*根据BitValue的值，将SCL置高电平或者低电平*/
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, (GPIO_PinState)BitValue);
}

/**
  * 函    数：jy61p写SDA高低电平
  * 参    数：要写入SDA的电平值，范围：0/1
  * 返 回 值：无
  * 说    明：当上层函数需要写SDA时，此函数会被调用
  *           用户需要根据参数传入的值，将SDA置为高电平或者低电平
  *           当参数传入0时，置SDA为低电平，当参数传入1时，置SDA为高电平
  */
void JY61p_W_SDA(uint8_t BitValue)
{
	/*根据BitValue的值，将SDA置高电平或者低电平*/
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, (GPIO_PinState)BitValue);
}

void JY61p_IIC_Start(void)
{
	JY61p_IIC_SDA_Init_Output();
 
	JY61p_W_SDA(1);
	delay_3us();
	JY61p_W_SCL(1);
	delay_3us();
 
	JY61p_W_SDA(0);
	delay_3us();
	JY61p_W_SCL(0);
	delay_3us();
}

void JY61p_IIC_Stop(void)
{
	JY61p_IIC_SDA_Init_Output();
    
	JY61p_W_SCL(0);
	JY61p_W_SDA(0);
 
	JY61p_W_SCL(1);
	delay_3us();
	JY61p_W_SDA(1);
	delay_3us();
}

uint8_t JY61p_IIC_SendAck(uint8_t AckBit)
{
	JY61p_IIC_SDA_Init_Output();
    
	JY61p_W_SCL(0);
	JY61p_W_SDA(0);
	delay_3us();
	if(!AckBit)\
        JY61p_W_SDA(0);
	else
        JY61p_W_SDA(1);
	JY61p_W_SCL(1);
	delay_3us();
	JY61p_W_SCL(0);
	JY61p_W_SDA(1);
	return 0;
}

uint8_t JY61p_IIC_WaitAck(void)
{
	char ack = 0;
	uint8_t ack_flag = 10;
 
	JY61p_IIC_SDA_Init_Input();
    
	delay_3us();
	JY61p_W_SCL(1);
	delay_3us();
	while( (JY61p_R_SDA()==1) && ( ack_flag ) )
	{
		ack_flag--;
		delay_3us();
	}
 
	if( ack_flag <= 0 )
	{
		JY61p_IIC_Stop();
		return 1;
	}
	else
	{
		JY61p_W_SCL(0);
		JY61p_IIC_SDA_Init_Output();
	}
	return ack;
}

void JY61p_IIC_SendByte(uint8_t dat)
{
	int i = 0;
	JY61p_IIC_SDA_Init_Output();
	JY61p_W_SCL(0);
 
	for( i = 0; i < 8; i++ )
	{
		JY61p_W_SDA( (dat & 0x80) >> 7 );
		__nop();
		JY61p_W_SCL(1);
		delay_3us();
		JY61p_W_SCL(0);
		delay_3us();
		dat<<=1;
	}
}

uint8_t JY61p_IIC_ReceiveByte(void)
{
	uint8_t i,receive=0;
	JY61p_IIC_SDA_Init_Input();
    
	for(i=0; i<8; i++ )
	{
		JY61p_W_SCL(0);
		delay_3us();
		JY61p_W_SCL(1);
		delay_3us();
		receive<<=1;
		if( JY61p_R_SDA() )
		{
			receive |= 1;
		}
		delay_3us();
	}
	JY61p_W_SCL(0);
	return receive;

}
uint8_t JY61p_Write(uint8_t addr, uint8_t reg, uint8_t len, uint8_t* buf)
{
	uint8_t i;
	JY61p_IIC_Start();
	JY61p_IIC_SendByte((addr<<1) | 0x00);//发送器件地址+写命令
	if(JY61p_IIC_WaitAck())
	{
		JY61p_IIC_Stop();
		return 1;
	}
	JY61p_IIC_SendByte(reg);
	JY61p_IIC_WaitAck();
	for(i=0; i<len; i++)
	{
		JY61p_IIC_SendByte(buf[i]);
		if(JY61p_IIC_WaitAck())
		{
			JY61p_IIC_Stop();
			return 1;
		}
	}
	JY61p_IIC_Stop();
	return 0;
}
uint8_t JY61p_Read(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf)
{
	JY61p_IIC_Start();
	JY61p_IIC_SendByte((addr<<1) | 0x00);//发送器件地址+写命令
	if(JY61p_IIC_WaitAck())
	{
		JY61p_IIC_Stop();
		return 1;
	}
	JY61p_IIC_SendByte(reg);
	JY61p_IIC_WaitAck();
	JY61p_IIC_Start();
	JY61p_IIC_SendByte((addr<<1) | 0x01);
	JY61p_IIC_WaitAck();
	while(len)
	{
		if(len==1)
		{
			*buf=JY61p_IIC_ReceiveByte();
			JY61p_IIC_SendAck(1);
		}
		else
		{
			*buf=JY61p_IIC_ReceiveByte(); // 1
			JY61p_IIC_SendAck(0);
		}
		len--;
		buf++;
	}
	JY61p_IIC_Stop();
	return 0;
}
uint8_t JY61p_Check(void)
{
    uint8_t ack = 0;
    JY61p_IIC_Start();
    JY61p_IIC_SendByte(JY61p_DeviceAddr<<1);
    ack = JY61p_IIC_WaitAck();
    JY61p_IIC_Stop();
    
    return ack;
}

// 全局变量，用于记录累积的旋转圈数
static int rotation_count = 0;
// 角度跳变处理函数
// 参数:
//   new_Angle: 从陀螺仪读取的原始角度 (-180 到 180 度)
//   last_Angle: 上一次经过处理的角度值
// 返回: 经过跳变处理后的平滑角度值
float Angle_jump_Process(float new_Angle, float last_Angle) 
{
    // 角度归一化到 -180 到 180 度
    new_Angle = fmod(new_Angle, 360.0f);
    if (new_Angle > 180.0f) new_Angle -= 360.0f;
    if (new_Angle < -180.0f) new_Angle += 360.0f;
    float delta = new_Angle - (last_Angle - rotation_count * 360.0f);  // 计算与上一次角度的差值
    
    if (delta < -180.0f)   // 检测并处理角度跳变
        rotation_count++; // 处理从 +180° 跳到 -180° 的情况，旋转圈数加 1
    else if (delta > 180.0f)    
        rotation_count--;// 处理从 -180° 跳到 +180° 的情况，旋转圈数减 1
    
    return new_Angle + rotation_count * 360.0f;// 返回累积角度
}
char angle_jump=0;		//设置是否处理  Yaw（偏航角）  角度跳变
float last_yaw=0.0f;	//上一次偏航角
void JY61p_Get(Acc_Param *a, EulerAngle_Param *p, Gyro_Param *v)
{
    uint8_t tmp[30];
    JY61p_Read(JY61p_DeviceAddr, JY61p_AX, 24, tmp);
    
    /**** 加速度 ****/
    a->Ax = ((short)(tmp[1]<<8) | tmp[0]) /32768.00f*16;
    a->Ay = ((short)(tmp[3]<<8) | tmp[2]) /32768.00f*16;
    a->Az = ((short)(tmp[5]<<8) | tmp[4]) /32768.00f*16;
    
    /**** 角速度 ****/
    v->Gx = ((short)(tmp[7]<<8) | tmp[6]) /32768.00f*2000;
    v->Gy = ((short)(tmp[9]<<8) | tmp[8]) /32768.00f*2000;
    v->Gz = ((short)(tmp[11]<<8) | tmp[10]) /32768.00f*2000;
    
    /**** JY61p没有 ****/
//   ((short)(tmp[13]<<8) | tmp[12]);
//   ((short)(tmp[15]<<8) | tmp[14]);
//   ((short)(tmp[17]<<8) | tmp[16]);
    
    /**** 欧拉角 ****/
    p->Roll  = ((short)(tmp[19]<<8) | tmp[18]) /32768.00f*180;
    p->Pitch = ((short)(tmp[21]<<8) | tmp[20]) /32768.00f*180;
    float raw_yaw = ((short)(tmp[23]<<8) | tmp[22]) /32768.00f*180;
    if(angle_jump==1)        //不使用处理非线性跳跃的函数
    {
        p->Yaw = raw_yaw;
    }
    else                     //使用处理非线性跳跃的函数解决非线性跳跃问题  
    {
        p->Yaw = Angle_jump_Process(raw_yaw, last_yaw);
        last_yaw = p->Yaw;
    }
}
