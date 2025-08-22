#include "bsp_spi.h"

/************************************************summary***************************************************/
/*			4线SPI SPI1（APB2） 预分频率4  SPI模式			  											  */
/*			使用非连续传输																				 */
/*			模式设置为主机仅发送		硬件模式开启DMA。未开启CRC	*/
/*			软件spi不知道能不能用捏   不能用就得延时                  */
/**********************************************************************************************************/


//硬件SPI读写W25Q64
//CS————PA4(推挽输出
//DI————PA6（上拉输入）
//CLK————PA5
//DO————PA7
//输出引脚配置为推挽输出，输入引|脚配置为浮空或上拉输入


#ifdef USE_HARDWARE_SPI

extern SPI_HandleTypeDef hspi1;
#define HSPI hspi1
static volatile uint8_t spi_dma_busy=0;


#else


#define SPI_SCK_PORT  GPIOA
#define SPI_SCK_PIN	GPIO_PIN_5

#define SPI_MOSI_PORT GPIOA
#define SPI_MOSI_PIN GPIO_PIN_7

#define SPI_MISO_PORT GPIOA
#define SPI_MISO_PIN GPIO_PIN_6

#define MOSI(x) HAL_GPIO_WritePin(SPI_MOSI_PORT,SPI_MOSI_PIN,(x)?GPIO_PIN_SET:GPIO_PIN_RESET)
#define SCK(x) HAL_GPIO_WritePin(SPI_SCK_PORT,SPI_SCK_PIN,(x)?GPIO_PIN_SET:GPIO_PIN_RESET)
#define MISO(x) HAL_GPIO_ReadPin(SPI_MISO_PORT,SPI_MOSI_PIN)

#endif


void SPI_WriteByte(uint8_t data)
{
	
	#ifdef USE_HARDWARE_SPI
	HAL_SPI_Transmit(&HSPI,&data,1,HAL_MAX_DELAY);//内部自定义^^
	//仅发送——因为写一个字节不在乎读到什么
	#else
	
	for(int i=0;i<8;i++)
	{
		(data &0x80)?MOSI(1):MOSI(0);
		SCK(1);
		data<<=1;
		SCK(0);//常态低电平 上升沿读取
	}
	
	#endif
	
}
//写byte：
//需要传输速度快 dma启动慢、逻辑复杂 反而不如直接发送

uint8_t SPI_ReadByte(void)
{
	#ifdef USE_HARDWARE_SPI
	uint8_t tx=0xFF;
	uint8_t rx=0;
	HAL_SPI_TransmitReceive(&HSPI,&tx,&rx,1,HAL_MAX_DELAY);
	return rx;
	//芯片是主机 从机不会主动发送 所以想接收 必须发一个读一个
	//只有主机能控制时钟线
	//如果是从机就可以用仅接收 因为有主机主动去发送
	#else
		uint8_t result=0;
		for(int i=0;i<8;i++)
		{
			result<<=1;
			SCK(1);
			if(MISO())
				result|=0x01;
			SCK(0);
		}
		return result;
	#endif	
}




void SPI_WriteBuffer(uint8_t *data,uint16_t len)
{
	while(len--)
		SPI_WriteByte(*data++);	//指针位置++
	
}





void SPI_ReadBuffer(uint8_t *data,int16_t len)
{
	while(len--)
		*data++ = SPI_ReadByte();
}

#ifdef USE_HARDWARE_SPI

HAL_StatusTypeDef SPI_WriteBuffer_DMA(uint8_t *data, uint16_t len)
{
	spi_dma_busy=1;
	return HAL_SPI_Transmit_DMA(&HSPI,data,len);
}

HAL_StatusTypeDef SPI_ReadBuffer_DMA(uint8_t *rxbuffer,uint16_t len)
{
	static uint8_t dummy_tx=0xFF;
	spi_dma_busy=1;
	return HAL_SPI_TransmitReceive_DMA(&HSPI,&dummy_tx,rxbuffer,len);
}

uint8_t SPI_DMA_BUSY(void)
{
	return spi_dma_busy;
}
void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi) {
    if (hspi == &HSPI) spi_dma_busy = 0;
}

void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi) {
    if (hspi == &HSPI) spi_dma_busy = 0;
}

#endif

//--------------------------------------------智能接口

#define DMA_LIMIT 32 //超过32字节使用DMA

void SPI_WriteSmart(uint8_t *data,uint16_t len)
{

	#ifdef USE_HARDWARE_SPI
		if(len>=DMA_LIMIT)
		{
			SPI_WriteBuffer_DMA(data,len);
			while(SPI_DMA_BUSY());//等待DMA完成
		}else{
			
			SPI_WriteBuffer(data,len);
		}
	#else
		SPI_WriteBuffer(data,len);
	#endif
	
}
void SPI_ReadSmart(uint8_t *data,uint16_t len)
{

	#ifdef USE_HARDWARE_SPI
		if(len>=DMA_LIMIT)
		{
			SPI_ReadBuffer_DMA(data,len);
			while(SPI_DMA_BUSY());//等待DMA完成
		}
		else{
			SPI_ReadBuffer(data,len);
		}
	#else
		SPI_ReadBuffer(data,len);
	#endif
}
