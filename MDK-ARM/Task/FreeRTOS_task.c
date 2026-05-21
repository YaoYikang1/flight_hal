#include "FreeRTOS_task.h"



// 定义LED结构体
LED_Struct led_left_top = {LED1_GPIO_Port, LED1_Pin};
LED_Struct led_right_top = {LED2_GPIO_Port, LED2_Pin};
LED_Struct led_right_bottom = {LED3_GPIO_Port, LED3_Pin};
LED_Struct led_left_bottom = {LED4_GPIO_Port, LED4_Pin};


// 遥控状态
Remote_Status remote_status = DISCONNECTED;

// 遥控数据
Remote_Struct remote_data;

// 飞行状态
Flight_Status flight_status = IDLE;

// 油门状态
Thr_Status thr_status = FREE;

// 陀螺仪数据
Gyro_Acc_Struct gyro_acc;

// 欧拉角数据
EulerAngle_Struct euler_angle;

// 飞行高度
uint16_t flight_height;
uint16_t fix_height;

// 电源任务 
void power_task(void *pvParameters);
#define POWER_TASK_PRIORITY 3
#define POWER_TASK_STACK_SIZE 128
// 电源芯片持续24s-40s就会关机，设置24s以内激活即可
#define POWER_TASK_PERIOD 10000
TaskHandle_t power_task_handle;

// 飞控任务
void flight_task(void *pvParameters);
#define FLIGHT_TASK_PRIORITY 4
#define FLIGHT_TASK_STACK_SIZE 128
#define FLIGHT_TASK_PERIOD 6
TaskHandle_t flight_task_handle;

// LED灯控任务
void led_task(void *pvParameters);
#define LED_TASK_PRIORITY 3
#define LED_TASK_STACK_SIZE 128
#define LED_TASK_PERIOD 50
TaskHandle_t led_task_handle;

// 通信任务
void communication_task(void *pvParameters);
#define COMMUNICATION_TASK_PRIORITY 4
#define COMMUNICATION_TASK_STACK_SIZE 128
#define COMMUNICATION_TASK_PERIOD 6
TaskHandle_t communication_task_handle;


void FreeRTOS_Start(void)
{
    // 先初始化MPU6050,I2C需要时序
    Int_MPU6050_Init();
    Int_VL53L1X_Init();

    // 1. 创建电源任务
    xTaskCreate(power_task, "power_task", POWER_TASK_STACK_SIZE, NULL, POWER_TASK_PRIORITY, &power_task_handle);

    // 2. 创建飞控任务
    xTaskCreate(flight_task, "flight_task", FLIGHT_TASK_STACK_SIZE, NULL, FLIGHT_TASK_PRIORITY, &flight_task_handle);

    // 3. 创建LED灯控任务
    xTaskCreate(led_task, "led_task", LED_TASK_STACK_SIZE, NULL, LED_TASK_PRIORITY, &led_task_handle);

    // 4. 创建通信任务
    xTaskCreate(communication_task, "communication_task", COMMUNICATION_TASK_STACK_SIZE, NULL, COMMUNICATION_TASK_PRIORITY, &communication_task_handle);

    //启动调度器
    vTaskStartScheduler();
}



/**
 * @brief 电源任务
 * 1.定时启动一次，避免进入低功耗模式(关机)
 * 2.如果收到关机信号，就关机
 */
void power_task(void *pvParameters)
{
    // 获取当前时间
    TickType_t tick_count = xTaskGetTickCount();
    while(1)
    {
        // 10s一个周期，如果收到关机信号，执行关机
        // 如果没有收到关机信号，执行开机
        /**
         * 任务间同步可以使用两种方法
         * 1. 二值信号量
         * 2. 任务通知，更简单，效率更高
         */
        // 收到通知返回1，未收到返回0
        uint32_t notify_result = ulTaskNotifyTake(pdTRUE, POWER_TASK_PERIOD);
        if(notify_result == 0)
        {
            Int_IP5305T_Start();
        }
        else
        {
            Int_IP5305T_Stop();
        }
    }
}


/**
 * @brief 飞控任务
 * 1. 根据获取参数计算电机转速
 * 2. 设置电机转速
 */
void flight_task(void *pvParameters)
{
    Int_Motor_Init();
    // 获取当前时间
    TickType_t tick_count = xTaskGetTickCount();
    while(1)
    {
        // 添加PID控制
        // 1. 获取陀螺仪数据
        App_Flight_Get_Gyro_Acc(&gyro_acc);

        // 2. 姿态解算，获取欧拉角
        App_Flight_Get_EulerAngle(&gyro_acc, &euler_angle, FLIGHT_TASK_PERIOD / 1000);

        // 3. 使用PID计算
        App_Flight_PID_Calculate(&gyro_acc, &euler_angle, &remote_data, FLIGHT_TASK_PERIOD / 1000);

        // 4. 获取高度
        Int_VL53L1X_GetDistance(&flight_height);

        // 5. 进行高度PID计算
        App_Flight_Fix_Height_PID(flight_height, fix_height, FLIGHT_TASK_PERIOD / 1000);

        // 根据状态设置电机转速
        App_Flight_Set_Speed(flight_status, &remote_data);


        vTaskDelayUntil(&tick_count, FLIGHT_TASK_PERIOD);
    }
}


/**
 * @brief LED任务
 * 1. 根据状态显示不同模式
 */
void led_task(void *pvParameters)
{
    // uint8_t count = 0;
    // 获取当前时间
    TickType_t tick_count = xTaskGetTickCount();
    while(1)
    {
        // 判断遥控状态，确定前两个的灯的情况
        switch (remote_status)
        {
        case DISCONNECTED:
            // 前两个灯灭
            Int_LED_TurnOff(&led_left_top);
            Int_LED_TurnOff(&led_right_top);
            break;
        case CONNECTED:
            // 前两个灯亮
            Int_LED_TurnOn(&led_left_top);
            Int_LED_TurnOn(&led_right_top);
            break;        
        default:
            break;
        }

        // 判断飞行状态，确定后两个灯的情况
        switch (flight_status)
        {
        case IDLE:
            // 慢闪
            // count ++;
            // if (count == 5)
            // {
            //     // 翻转引脚
            //     HAL_GPIO_TogglePin(led_right_bottom.port, led_right_bottom.pin);
            //     HAL_GPIO_TogglePin(led_left_bottom.port, led_left_bottom.pin);
            //     count = 0;
            // }

            // 调用闪烁函数
            Int_LED_Blink(&led_right_bottom, 500);
            Int_LED_Blink(&led_left_bottom, 500);            
            break;
        case NORMAL:
            // 快闪，翻转引脚
            // HAL_GPIO_TogglePin(led_right_bottom.port, led_right_bottom.pin);
            // HAL_GPIO_TogglePin(led_left_bottom.port, led_left_bottom.pin);
            Int_LED_Blink(&led_right_bottom, 100);
            Int_LED_Blink(&led_left_bottom, 100);
            break;
        case FIX_HIGHT:
            Int_LED_TurnOn(&led_right_bottom);
            Int_LED_TurnOn(&led_left_bottom);
            break;  
        case FAULT:
            Int_LED_TurnOff(&led_right_bottom);
            Int_LED_TurnOff(&led_left_bottom);
            break;                    
        default:
            break;
        }

        // 50ms
        vTaskDelayUntil(&tick_count, LED_TASK_PERIOD);
    }    
}


/**
 * @brief 通信任务
 * 1. 接收遥控数据
 * 2. 发送飞控数据
 */
void communication_task(void *pvParameters)
{
    // 初始化SI24R1
    Int_SI24R1_Init();

    // 获取当前时间
    TickType_t tick_count = xTaskGetTickCount();


    while(1)
    { 
        // 接收遥控数据
        Com_Status isReceived = App_Comm_Rx_Data(&remote_data);

        // 判断连接状态
        App_Comm_Rx_Handle_Connect(isReceived, &remote_status);

        // 判断关机逻辑，收到关机信号之后，直接关机即可
        if(isReceived == COM_OK)
        {
            if(remote_data.SHUT_DOWN == 1)
            {
                // 当前这一次收到了关机信号
                // 给电源任务发送一个任务通知
                xTaskNotifyGive(power_task_handle);
            }
        }

        // 判断飞行状态，整个函数都在高速调用，循环不断
        App_Comm_Rx_Handle_Flight(remote_status, &remote_data, &flight_status, &thr_status);

        vTaskDelayUntil(&tick_count, COMMUNICATION_TASK_PERIOD);
    }
}

