#ifndef Chassis_H
#define Chassis_H

/**********************头文件区***********************/


#include "cmsis_os.h"
#include "main.h"
#include "app_PID.h"
//#include "tim.h"
//#include "arm_math.h"
#include "math.h"
#include "BluetTeeth.h"

/***********************宏定义区**********************/

#define AIN1_L_GPIO_Port GPIOC
#define AIN1_L_Pin       GPIO_PIN_8
#define AIN2_L_GPIO_Port GPIOC
#define AIN2_L_Pin       GPIO_PIN_9
#define PWM_L_TIM        &htim4
#define PWM_L_CHANNEL    TIM_CHANNEL_1

#define BIN1_R_GPIO_Port GPIOA
#define BIN1_R_Pin       GPIO_PIN_8
#define BIN2_R_GPIO_Port GPIOA
#define BIN2_R_Pin       GPIO_PIN_9
#define PWM_R_TIM        &htim4
#define PWM_R_CHANNEL    TIM_CHANNEL_2


//轮子转一圈所对应的编码器产生的总脉冲数
#define TOTAL_PULSE 2464
#define PI 3.14159f
#define WHEEL_RADIUS  0.325f//猜测轮子半径
#define L 0.05f//猜测两轮间距
#define TARGET_CAR_SPEED 0.3f 
//单位m/s

#define PWM_TIM       &htim4
#define PWM_LEFT_CH   TIM_CHANNEL_1
#define PWM_RIGHT_CH  TIM_CHANNEL_2
#define PWM_MAX 999

/***********************PID定义区*********************/
fp32 wheel_left_pos_pid[5]= {	1.0f ,	0.0f,		0.0f,		3000.0f,		 0.0f	};
fp32 wheel_right_pos_pid[5]= {	1.0f ,	0.0f,		0.0f,		3000.0f,		 0.0f	};
fp32 wheel_left_speed_pid[5]= {	1.0f ,	0.0f,		0.0f,		3000.0f,		 0.0f	};
fp32 wheel_right_speed_pid[5]= {	1.0f ,	0.0f,		0.0f,		3000.0f,		 0.0f	};
/***********************结构体区**********************/
//定义编码器结构体
typedef struct {
    TIM_HandleTypeDef *htim;//对应用来计数的定时器
	int16_t cnt;
    int16_t last_cnt;//上一次测得的脉冲数
	int16_t delta;
    int32_t total_cnt;  // 累加脉冲数
    float speed_rps;    // 当前速度 (圈/s)
    float position_rad; // 当前角度（弧度）
} Encoder_t;

//定义轮子结构体
typedef struct {
    Encoder_t encoder;
    pid_type_def speed_pid;
    pid_type_def pos_pid;     // 可选
    float target_speed; // rps  
	fp32 now_speed;
	fp32 now_pos;
	fp32 target_rps;
	fp32 pwm;// 输出PWM占空比
} Wheel_t;

//定义车结构体
typedef struct {
    Wheel_t left_wheel;
	Wheel_t right_wheel;
	fp32 car_speed_now;
	fp32 car_w_now;
	fp32 car_target_speed;
	fp32 car_direction;
	fp32 car_state;
} Car_t;


/**********************外部变量区*********************/
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;

/**********************函数声名区*********************/
void wheelspeed_calculate(Car_t* car);//差速解算的逆解算 由车速得到轮速
void vehiclespeed_calculat(Car_t* car);//差速解算的正解算 由轮速得到车速
void Encoder_Update(Encoder_t *enc, float dt);
void Set_Car_Speed(float v, float w);

void Chassis_PID_init(Car_t *car);
void Set_Motor_PWM(uint8_t side, float pwm);
void AdjustPID(int num);
	

#endif

