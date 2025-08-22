#include "BluetTeeth.h"




uint8_t rx_buff[BUFF_SIZE];
uint8_t tx[]="openopenplz";
int* motor_num;

//格式:1:p=1.1,i=3.3,d=2.7
//最开头的数字表示对应的电机
//现在默认0号是左轮电机位置pid 1号是左电机速度pid
//2号是右轮位置pid  3是右轮速度pid
//float String_FindNum(char main_string[], char child_string[])
//{
//	*motor_num = atoi(main_string);
//	
//	
//    char *p = strstr(main_string, child_string);
//    char num_char[16];
//    
//    if(p == NULL) return 0.0f; // 或自定义 CantFind

//    p += strlen(child_string); // 跳到数字开始位置

//    uint8_t i = 0;
//    while (*p != ',' && *p != '\0' && i < sizeof(num_char)-1)
//    {
//        num_char[i++] = *p++;
//    }
//    num_char[i] = '\0';  // 添加结束符

//    return atof(num_char);
//}

float kp,ki,kd;
float String_FindNum(char main_string[], char child_string[], int *motor_num)
{
    *motor_num = atoi(main_string); 

    char *p = strstr(main_string, child_string);
    char num_char[16];

    if (p == NULL) return NAN;   

    p += strlen(child_string);   

    uint8_t i = 0;
    while (*p != ',' && *p != '\0' && i < sizeof(num_char)-1)
    {
        num_char[i++] = *p++;
    }
    num_char[i] = '\0';

    return atof(num_char);
}
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef * huart, uint16_t Size)
{
    if (huart->Instance == USART2)
    {
        if (Size <= BUFF_SIZE)
        {
            HAL_UARTEx_ReceiveToIdle_DMA(&huart2, rx_buff, BUFF_SIZE);
            HAL_UART_Transmit(&huart2, rx_buff, Size, 0xffff);
            __HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);

            int motor_num;
            float *pid_array = NULL;

            //找对应 PID 数组
            (void)String_FindNum((char*)rx_buff, "p=", &motor_num);  
            switch (motor_num) {
                case 0: pid_array = wheel_left_pos_pid;   break;
                case 1: pid_array = wheel_left_speed_pid; break;
                case 2: pid_array = wheel_right_pos_pid;  break;
                case 3: pid_array = wheel_right_speed_pid;break;
                default: break;  // 无效 motor_num
            }

            if (pid_array != NULL) {
                float kp = String_FindNum((char*)rx_buff, "p=", &motor_num);
                float ki = String_FindNum((char*)rx_buff, "i=", &motor_num);
                float kd = String_FindNum((char*)rx_buff, "d=", &motor_num);

                if (!isnan(kp)) pid_array[0] = kp;
                if (!isnan(ki)) pid_array[1] = ki;
                if (!isnan(kd)) pid_array[2] = kd;
            }
        }
    }
}

//void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef * huart, uint16_t Size)
//{
//    if(huart->Instance == USART2)
//    {
//        if (Size <= BUFF_SIZE)
//        {
//            HAL_UARTEx_ReceiveToIdle_DMA(&huart2, rx_buff, BUFF_SIZE); // 接收完毕后重启
//            HAL_UART_Transmit(&huart2, rx_buff, Size, 0xffff);         // 将接收到的数据再发出
//            __HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);		   // 手动关闭DMA_IT_HT中断
//			 kp = String_FindNum((char*)rx_buff, "p=");
//			 ki = String_FindNum((char*)rx_buff, "i=");
// kd = String_FindNum((char*)rx_buff, "d=");
////            memset(rx_buff, 0, BUFF_SIZE);							   // 清除接收缓存
//        }
//        else  // 接收数据长度大于BUFF_SIZE，错误处理
//        {
//            
//        }
//    }
//}

void HAL_UART_ErrorCallback(UART_HandleTypeDef * huart)
{
    if(huart->Instance == USART2)
    {
		HAL_UARTEx_ReceiveToIdle_DMA(&huart2, rx_buff, BUFF_SIZE); // 接收发生错误后重启
		__HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);		   // 手动关闭DMA_IT_HT中断
		memset(rx_buff, 0, BUFF_SIZE);							   // 清除接收缓存
        
    }
}



