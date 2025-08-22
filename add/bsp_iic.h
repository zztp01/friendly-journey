#ifndef __BSP_IIC_H
#define __BSP_IIC_H

#include "struct_typedef.h"
#include "main.h"
#include "bsp_delay.h"


void IIC_Init(void);
uint8_t IIC_ReadBit(void);
void IIC_Start(void);
void IIC_Stop(void);
void IIC_SendByte(uint8_t data);
uint8_t IIC_ReceiveByte(void);
void IIC_SendAck(uint8_t ackbit);
uint8_t IIC_ReceiveAck(void);






#endif
