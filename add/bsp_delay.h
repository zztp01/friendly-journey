#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H


#include "stm32f1xx_hal.h"
#include "main.h"
#include "tim.h"
#include "struct_typedef.h"
#include "cmsis_os.h"

void DWT_Init(void);
void delay_us(uint32_t xus);
void delay_ms(uint32_t ms);
void Timer_delay_us(uint32_t xus);
void Timer_delay_ms(uint32_t ms);
void freertos_delay_us(u32 nus);
void freertos_delay_ms(uint32_t ms);










#endif
