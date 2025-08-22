
#include "struct_typedef.h"
#include "string.h"
#include "main.h"
#include "math.h"
#include "stdlib.h"
#include "app_PID.h"

#define BUFF_SIZE	100

extern UART_HandleTypeDef huart2;
extern DMA_HandleTypeDef hdma_usart2_rx;
extern DMA_HandleTypeDef hdma_usart2_tx;

float String_FindNum(char main_string[], char child_string[], int *motor_num);
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);

extern fp32 wheel_left_pos_pid[5];
extern fp32 wheel_right_pos_pid[5];
extern fp32 wheel_left_speed_pid[5];
extern fp32 wheel_right_speed_pid[5];
