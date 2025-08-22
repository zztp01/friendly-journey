#include "bsp_iic.h"

/************************************************summary***************************************************/
/*																										  */
/*			延时时间需要根据单片机速度对应修改><																							  */
/*			不建议使用硬件iic因为有bug 用软件即可(>^ω^<)                                                  
																					*/
/**********************************************************************************************************/




//对选择的引脚进行宏封装
#define I2C_SCL_PIN    GPIO_PIN_8
#define I2C_SDA_PIN    GPIO_PIN_9
#define I2C_GPIO_PORT  GPIOA
#define IIC_SCL(x)	HAL_GPIO_WritePin(I2C_GPIO_PORT,I2C_SCL_PIN,(x)?GPIO_PIN_SET:GPIO_PIN_RESET)
#define IIC_SDA(x)	HAL_GPIO_WritePin(I2C_GPIO_PORT,I2C_SDA_PIN,(x)?GPIO_PIN_SET:GPIO_PIN_RESET)



//配置总线为输出开漏
void IIC_Init(void){
	
	//MX_GPIO_Init里已经把pb6和pb7设置成高速和开漏了
	//初始化把两个端口设置成高电平 总线空闲
	IIC_SCL(1);
	IIC_SDA(1);
}


//读一位
uint8_t IIC_ReadBit(void)
{
	uint8_t bitvalue;
	bitvalue = HAL_GPIO_ReadPin(I2C_GPIO_PORT, I2C_SDA_PIN);
//	I2C_DELAY();
	return bitvalue;
}



void IIC_Start(void)
{
	//确保scl和sda都在释放高电平状态
	IIC_SDA(1);//先释放SDA兼容重复起始条件
	IIC_SCL(1);
	delay_us(4);
	//先拉低sda 再拉低scl
	IIC_SDA(0);
	delay_us(4);
	IIC_SCL(0);
}

void IIC_Stop(void)
{
	//确保SDA低电平
	IIC_SDA(0);
	delay_us(4);
	//先释放scl再释放sda
	IIC_SCL(1);
	IIC_SDA(1);
	delay_us(4);
}


//发送一个字节
void IIC_SendByte(uint8_t data)
{
	IIC_SCL(0);
	//当scl低电平（之前已经保证） 变换数据 高电平保持数据稳定
	//高位先行
	//每放完一位后都让scl回归高电平 读取完之后再拉低回到低电平
	uint8_t i;
	for (i = 0; i < 8; i++) 
	{
		if((data & (0x80 >> i)) ==0)//0x80 0x40 0x20...取最高位次高位等等
		{
			IIC_SDA(0);
		}
		else{
			IIC_SDA(1);
		}
		delay_us(2);
		//放好一位数据后释放scl  再拉低scl驱动时钟滴答
		IIC_SCL(1);
		delay_us(2);
		IIC_SCL(0);
		delay_us(2);
	}
}

//接收一个字节
uint8_t IIC_ReceiveByte(void)
{
	uint8_t byte=0x00;
	uint8_t i;
	//主机先释放sda控制权交给从机
	IIC_SDA(1);
	delay_us(2);
	
	for(i=0;i<8;i++)
	{
		//scl高电平时读取数据
		IIC_SCL(1);
		delay_us(2);
		
		if(IIC_ReadBit() ==1)	
		{ 
			byte |=(0x80 >> i);
		}//读到为1对应位置1 否则还是0x00
		delay_us(1);
		IIC_SCL(0);
		delay_us(2);
	}
	return byte;
}

//发送应答：发送一位
void IIC_SendAck(uint8_t ackbit)
{
		if(ackbit ==0)
		{
			IIC_SDA(0);
		}
		else{
			IIC_SDA(1);
		}
		delay_us(2);
		IIC_SCL(1);
		delay_us(2);
		IIC_SCL(0);
}

//接受应答：接受一位
uint8_t IIC_ReceiveAck(void)
{
	uint8_t ackbit=0;
	IIC_SDA(1);
	delay_us(2);
	IIC_SCL(1);
	delay_us(2);
	ackbit = IIC_ReadBit();
	IIC_SCL(0);
	return ackbit;
}


