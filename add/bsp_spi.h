#ifndef __BSP_SPI_H
#define __BSP_SPI_H


#define USE_HARDWARE_SPI  //默认使用硬件SPI 注释则使用软件SPI（引脚与硬件同）


#include "struct_typedef.h"
#include "main.h"

void SPI_WriteByte(uint8_t data);
uint8_t SPI_ReadByte(void);

void SPI_WriteBuffer(uint8_t *data,uint16_t len);

void SPI_ReadBuffer(uint8_t *data,int16_t len);
HAL_StatusTypeDef SPI_WriteBuffer_DMA(uint8_t *data, uint16_t len);

HAL_StatusTypeDef SPI_ReadBuffer_DMA(uint8_t *rxbuffer,uint16_t len);
uint8_t SPI_DMA_BUSY(void);
void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi);
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi);
//--------------------------------------------智能接口
void SPI_WriteSmart(uint8_t *data,uint16_t len);
void SPI_ReadSmart(uint8_t *data,uint16_t len);






#endif
