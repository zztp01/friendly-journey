#include "Chassis.h"
Car_t car01;




extern uint8_t rx_buff[BUFF_SIZE];
/******************************************************控制入口**********************************/

fp32 v,w;//整车的目标速度和线速度

void  Chassis_Task(void const * argument)
{
	const TickType_t xDelay5ms = pdMS_TO_TICKS( 5UL );
	TickType_t xLastWakeTime;
	xLastWakeTime = xTaskGetTickCount();
	
	//开启定时器的编码器计数 读取左右轮的脉冲数
	HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL); // 左轮
	HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL); // 右轮
	//开启左右轮的pwm输出
	HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1); 
	HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_2); 
	
	
	//开启蓝牙串口
	  HAL_UARTEx_ReceiveToIdle_DMA(&huart2, rx_buff, BUFF_SIZE);
	__HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);		
	
	
	Chassis_PID_init(&car01);
	
	for(;;)
	{ 

    //编码器更新
    Encoder_Update(&car01.left_wheel.encoder, xDelay5ms);
    Encoder_Update(&car01.right_wheel.encoder,xDelay5ms);

    //当前轮速（m/s）
    car01.left_wheel.now_speed  = car01.left_wheel.encoder.speed_rps  * 2 * PI * WHEEL_RADIUS;
    car01.right_wheel.now_speed = car01.right_wheel.encoder.speed_rps * 2 * PI * WHEEL_RADIUS;

    //正解算整车速度
    vehiclespeed_calculat(&car01);

    //当前轮子圈数
    car01.left_wheel.now_pos  = (float)car01.left_wheel.encoder.total_cnt  / TOTAL_PULSE;
    car01.right_wheel.now_pos = (float)car01.right_wheel.encoder.total_cnt / TOTAL_PULSE;
//如果用双环：
//    //外环——位置 PID 输出目标速度（单位是rps）
//    car01.left_wheel.target_rps  = PID_calc(&car01.left_wheel.pos_pid, car01.left_wheel.now_pos,10000);
//    car01.right_wheel.target_rps = PID_calc(&car01.right_wheel.pos_pid, car01.right_wheel.now_pos, 10000);//表示轮子转多少圈

//    //内环——速度 PID 输出 PWM
//    car01.left_wheel.pwm = PID_calc(&car01.left_wheel.speed_pid, car01.left_wheel.encoder.speed_rps, car01.left_wheel.target_rps);
//    car01.right_wheel.pwm = PID_calc(&car01.right_wheel.speed_pid, car01.right_wheel.encoder.speed_rps, car01.right_wheel.target_rps);
    
//如果用单环：
	
	
	Set_Car_Speed(0.2f, 0.0f);      // 设置目标速度（前进）
    wheelspeed_calculate(&car01);  // 解算出左右轮速度
    car01.left_wheel.target_rps = car01.left_wheel.now_speed / (2*PI*WHEEL_RADIUS);
    car01.right_wheel.target_rps = car01.right_wheel.now_speed / (2*PI*WHEEL_RADIUS);
car01.left_wheel.pwm = PID_calc(&car01.left_wheel.speed_pid, car01.left_wheel.encoder.speed_rps, car01.left_wheel.target_rps);
   car01.right_wheel.pwm = PID_calc(&car01.right_wheel.speed_pid, car01.right_wheel.encoder.speed_rps, car01.right_wheel.target_rps);

    //输出pwm
	Set_Motor_PWM(0, car01.left_wheel.pwm);//左车轮
	Set_Motor_PWM(1, car01.right_wheel.pwm);//右车轮
	vTaskDelayUntil(&xLastWakeTime, xDelay5ms);
	}
}





void wheelspeed_calculate(Car_t* car)//差速解算的逆解算 由车速得到轮速
{
	car->left_wheel.now_speed=car->car_speed_now - car->car_w_now * L/2;
	car->right_wheel.now_speed=car->car_speed_now + car->car_w_now * L/2;
}
void vehiclespeed_calculat(Car_t* car)//差速解算的正解算 由轮速得到车速
{
	car->car_speed_now = 0.5f*car->left_wheel.now_speed  +  0.5f*car->right_wheel.now_speed;
	car->car_w_now     = -   car->left_wheel.now_speed/L+car->right_wheel.now_speed/L;
}




//编码器的计数值更新——每5ms调用一次 进行更新 
//dt是两次调用之间的时间差 单位是ms
void Encoder_Update(Encoder_t *enc, float dt)
{
	//读寄存器 获取编码器的累计脉冲数
    enc->cnt = __HAL_TIM_GET_COUNTER(enc->htim);
    enc->delta = enc->cnt - enc->last_cnt;
    
    //限制范围在-32768到+32768
	//选这个数是因为我的tim2 和tim3 最大计数值为65535
	//delta的正负表示轮子正反转
    if (enc->delta > 32767) enc->delta -= 65536;
    if (enc->delta < -32768) enc->delta += 65536;

    enc->last_cnt = enc->cnt;
    enc->total_cnt += enc->delta;

    // 计算当前轮子的角速度 单位rps
    enc->speed_rps = (float)enc->delta / 2464.0f / dt *1000;

    // 计算累计角度
    enc->position_rad = 2 * PI * enc->total_cnt / 2464.0f;
}

// 设置整车线速度和角速度
void Set_Car_Speed(float v, float w)
{
    car01.car_speed_now = v;
    car01.car_w_now = w;
}





void Chassis_PID_init(Car_t *car)
{
	PID_init(&car->left_wheel.pos_pid ,PID_POSITION,wheel_left_pos_pid,wheel_left_pos_pid[3]	,wheel_left_pos_pid[4],0,0,0);
	PID_init(&car->right_wheel.pos_pid ,PID_POSITION  ,wheel_right_pos_pid, wheel_right_pos_pid[3], wheel_right_pos_pid[4],0,0,0);
	PID_init(&car->left_wheel.speed_pid ,PID_POSITION,wheel_left_speed_pid,wheel_left_speed_pid[3]	,wheel_left_speed_pid[4],0,0,0);
	PID_init(&car->right_wheel.speed_pid ,PID_POSITION  ,wheel_right_speed_pid, wheel_right_speed_pid[3], wheel_right_speed_pid[4],0,0,0);
}


void Set_Motor_PWM(uint8_t side, float pwm)
{
    int dir = (pwm >= 0) ? 1 : -1;
    uint16_t pwm_val = (uint16_t)(fabs(pwm));
    if (pwm_val > PWM_MAX) pwm_val = PWM_MAX;

    if (side == 0)//表示左车轮
    {
        HAL_GPIO_WritePin(AIN1_L_GPIO_Port, AIN1_L_Pin, dir > 0 ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(AIN2_L_GPIO_Port, AIN2_L_Pin, dir > 0 ? GPIO_PIN_RESET : GPIO_PIN_SET);
        __HAL_TIM_SET_COMPARE(PWM_TIM, PWM_LEFT_CH, pwm_val);
    }
    else if (side == 1)//右车轮
    {
        HAL_GPIO_WritePin(BIN1_R_GPIO_Port, BIN1_R_Pin, dir > 0 ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(BIN2_R_GPIO_Port, BIN2_R_Pin, dir > 0 ? GPIO_PIN_RESET : GPIO_PIN_SET);
        __HAL_TIM_SET_COMPARE(PWM_TIM, PWM_RIGHT_CH, pwm_val);
    }
}


