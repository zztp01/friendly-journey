#include "bsp_delay.h"

extern void vPortSetupTimerInterrupt( void );
/************************************************summary***************************************************/
/*				适用于STM32F1及STM32F4系列																						  */
/*																										  */
/*																										  */
/**********************************************************************************************************/


//DWT延时
//建议使用 比TIM定时器更精准 需要注意有些芯片可能没有DWT
//默认不会自动启用DWT 需要首先进行初始化
void DWT_Init(void)
{
	//使能DWT寄存器
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	//复位计数器
	DWT->CYCCNT = 0;
	//启用计数器
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
	
}
void delay_us(uint32_t xus)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks;

    ticks = xus * (HAL_RCC_GetHCLKFreq() / 1000000);  // STM32F1 HCLK 默认 72MHz  STM32F4 HCLK 默认 168MHz
    while ((DWT->CYCCNT - start) < ticks);
}

void delay_ms(uint32_t ms)
{
	while(ms--)
		delay_us(1000);	
}











//基于硬件定时器TIM2
//需要在cubemx中设置定时器为TIM2  定时器预分频器72分频 自动重装载寄存器1分频（1us计时一次）

void Timer_delay_us(uint32_t xus)
{
	__HAL_TIM_SET_COUNTER(&htim2,0);//清除计数器数值
	while(__HAL_TIM_GET_COUNTER(&htim2)<xus);//等待计数器数值达到xus个us
}

void Timer_delay_ms(uint32_t ms)
{
	__HAL_TIM_SET_AUTORELOAD(&htim2,ms*1000);
	__HAL_TIM_SET_COUNTER(&htim2,0);
	HAL_TIM_Base_Start(&htim2);
	
	while(__HAL_TIM_GET_COUNTER(&htim2) < ms*1000);
	
	HAL_TIM_Base_Stop(&htim2);
	
}
//此函数如果是使用在SPI/IIC通信 freertos多任务中有风险
//在freertos中while忙等不是确定性延时



//基于freetros的微秒级延时(占用CPU)
//FreeRTOS的节拍器就是使用的SysTick(系统滴答)定时器 需要在cubemx中设置时钟源【不】为 SysTick

/**
  * @brief  微秒级延时
  * @param  xus 延时时长，范围：0~233015
  * @retval 无
  */
//操作步骤：
//a.根据延时时间和定时器所选时钟频率，计算出定时器要计数的时间数值；
//b.获取当前数值寄存器的数值；
//c.以当前数值为基准开始计数；
//d.当所计数值等于（大于）需要延时的时间数值时退出。
//注：计数时间值的计算，我们以延时10us，时钟频率为72MHZ的STM32F103C8T6来计算，
//        计数值 = 延时时间/1S × 时钟频率 = 0.000 01/1 *72 000 000 =  720
//        
//freertos的调度单位是Tick（默认1ms） 所以vtaskdelay和vtaskdelayuntil只能做到ms级延时
//如下的us级延时只能阻塞CPU

void freertos_delay_us(u32 nus)
{ 
       u32 ticks;
       u32 told,tnow,reload,tcnt=0;
       if((0x0001&(SysTick->CTRL)) ==0)    //定时器未工作
              vPortSetupTimerInterrupt();  //初始化定时器//这个函数是虚函数 在port.c里被重定义><
 
       reload = SysTick->LOAD;                     //获取重装载寄存器值
       ticks = nus * (SystemCoreClock / 1000000);  //计数时间值
       
       vTaskSuspendAll();//阻止OS调度，防止打断us延时
       told=SysTick->VAL;  //获取当前数值寄存器值（开始时数值）
       while(1)
       {
              tnow=SysTick->VAL; //获取当前数值寄存器值
              if(tnow!=told)  //当前值不等于开始值说明已在计数
              {         
                     if(tnow<told)  //当前值小于开始数值，说明未计到0
                          tcnt+=told-tnow; //计数值=开始值-当前值
 
                     else     //当前值大于开始数值，说明已计到0并重新计数
                            tcnt+=reload-tnow+told;   //计数值=重装载值-当前值+开始值  （
                                                      //已从开始值计到0） 
 
                     told=tnow;   //更新开始值
                     if(tcnt>=ticks)break;  //时间超过/等于要延迟的时间,则退出.
              } 
       }  
       xTaskResumeAll();	//恢复OS调度		   
} 
//SystemCoreClock为系统时钟(system_stmf4xx.c中)，通常选择该时钟作为
//systick定时器时钟，根据具体情况更改77

void freertos_delay_ms(uint32_t ms)
{
	vTaskDelay(pdMS_TO_TICKS(ms));
}







//上面几种us级延时都是阻塞式的
//想不用阻塞式需要调用中断 但是频繁调用中断对于需要精准时序的通信来说可能会出现问题
//反正延时时间不长（几us）不必要用非阻塞式


