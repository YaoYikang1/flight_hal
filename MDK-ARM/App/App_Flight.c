#include "App_Flight.h"


extern TaskHandle_t communication_task_handle;
// 定义电机结构体
Motor_Struct motor_left_top = {&htim3, TIM_CHANNEL_1, 0};
Motor_Struct motor_right_top = {&htim2, TIM_CHANNEL_2, 0};
Motor_Struct motor_right_bottom = {&htim1, TIM_CHANNEL_3, 0};
Motor_Struct motor_left_bottom = {&htim4, TIM_CHANNEL_4, 0};

Gyro_Struct last_gyro;

// PID参数
// 俯仰角
// 一共需要调节6个参数，不使用积分部分，使用4个参数
// 首先确定内环参数，内环参数是可以单独使用的
// 内环调节完成实现的效果，尽量保证角速度为0，表现为偏转过程会停顿
// 再调节外环，调节完成外环参数，飞机倾斜之后会恢复
PID_Struct pid_pitch = {.kp = -7.0f, .ki = 0.0f, .kd = 0.0f};
PID_Struct pid_gyro_y = {.kp = 3.0f, .ki = 0.0f, .kd = 0.2f};

// 横滚角
PID_Struct pid_roll = {.kp = -7.0f, .ki = 0.0f, .kd = 0.0f};
PID_Struct pid_gyro_x = {.kp = -3.0f, .ki = 0.0f, .kd = -0.2f};

// 偏航角
// 内环调节完成之后，手拨动飞机，会尽量停止旋转，但是不会回转
// 外环调节完成之后，手波动飞机，会恢复偏转
PID_Struct pid_yaw = {.kp = -3.0f, .ki = 0.0f, .kd = 0.0f};
PID_Struct pid_gyro_z = {.kp = -1.5f, .ki = 0.0f, .kd = 0.0f};

// 高度
// 使用串级PID计算：外环：高度  内环：Z轴速度
PID_Struct pid_height = {.kp = -3.0f, .ki = 0.0f, .kd = -0.01f};
PID_Struct pid_z_speed = {.kp = -1.2f, .ki = 0.0f, .kd = -0.01f};


void App_Flight_Set_Speed(Flight_Status flight_status, Remote_Struct *remote_data)
{
    switch (flight_status)
    {
    case IDLE:
        // 加锁静止状态
        motor_left_bottom.speed = 0;
        motor_left_top.speed = 0;
        motor_right_bottom.speed = 0;
        motor_right_top.speed = 0;
        break;
    case NORMAL:
        // 摇控杆往前推，俯仰角变大，飞机向前飞，后边电机转速快
        // 摇控杆向右飞，横滚角变大，飞机向右飞，左边电机转速快
        // 旋转摇杆向右推，偏航角变大，顺时针旋转
        // 方向摇杆直接控制电机转速，力度太大，需要等比例缩小
        // motor_left_bottom.speed = remote_data->THR + ((remote_data->PIT - 500) + (remote_data->ROL - 500) + (remote_data->YAW - 500)) / 10;
        // motor_left_top.speed = remote_data->THR - ((remote_data->PIT - 500) - (remote_data->ROL - 500) + (remote_data->YAW - 500)) / 10;
        // motor_right_bottom.speed = remote_data->THR + ((remote_data->PIT - 500) - (remote_data->ROL - 500) - (remote_data->YAW - 500)) / 10;
        // motor_right_top.speed = remote_data->THR - ((remote_data->PIT - 500) + (remote_data->ROL - 500) - (remote_data->YAW - 500)) / 10;

        // 将PID计算结果作用于电机转速
        motor_left_top.speed = LIMIT(LIMIT(remote_data->THR, 0, 800) + pid_gyro_y.output + pid_gyro_x.output + pid_gyro_z.output, 0, 1000);
        motor_right_top.speed = LIMIT(LIMIT(remote_data->THR, 0, 800) + pid_gyro_y.output - pid_gyro_x.output - pid_gyro_z.output, 0, 1000);
        motor_left_bottom.speed = LIMIT(LIMIT(remote_data->THR, 0, 800) - pid_gyro_y.output + pid_gyro_x.output - pid_gyro_z.output, 0, 1000);
        motor_right_bottom.speed = LIMIT(LIMIT(remote_data->THR, 0, 800) - pid_gyro_y.output - pid_gyro_x.output + pid_gyro_z.output, 0, 1000);
        break;
    case FIX_HIGHT:
        motor_left_top.speed = LIMIT(LIMIT(remote_data->THR, 0, 800) + pid_gyro_y.output + pid_gyro_x.output + pid_gyro_z.output + LIMIT(pid_z_speed.output, -150, 150), 0, 1000);
        motor_right_top.speed = LIMIT(LIMIT(remote_data->THR, 0, 800) + pid_gyro_y.output - pid_gyro_x.output - pid_gyro_z.output + LIMIT(pid_z_speed.output, -150, 150), 0, 1000);
        motor_left_bottom.speed = LIMIT(LIMIT(remote_data->THR, 0, 800) - pid_gyro_y.output + pid_gyro_x.output - pid_gyro_z.output + LIMIT(pid_z_speed.output, -150, 150), 0, 1000);
        motor_right_bottom.speed = LIMIT(LIMIT(remote_data->THR, 0, 800) - pid_gyro_y.output - pid_gyro_x.output + pid_gyro_z.output + LIMIT(pid_z_speed.output, -150, 150), 0, 1000);
        break;
    case FAULT:
        if(motor_left_bottom.speed > 0)
        {
            motor_left_bottom.speed -= 10;
            if(motor_left_bottom.speed < 0)
            {
                motor_left_bottom.speed = 0;
            }
        }

        if(motor_left_top.speed > 0)
        {
            motor_left_top.speed -= 10;
            if(motor_left_top.speed < 0)
            {
                motor_left_top.speed = 0;
            }
        }

        if(motor_right_bottom.speed > 0)
        {
            motor_right_bottom.speed -= 10;
            if(motor_right_bottom.speed < 0)
            {
                motor_right_bottom.speed = 0;
            }
        }

        if(motor_right_top.speed > 0)
        {
            motor_right_top.speed -= 10;
            if(motor_right_top.speed < 0)
            {
                motor_right_top.speed = 0;
            }
        }

        // 电机转速全部为0
        if(motor_left_bottom.speed == 0 && motor_left_top.speed == 0 && motor_right_bottom.speed == 0 && motor_right_top.speed == 0)
        {
            // 故障处理完成
            xTaskNotifyGive(communication_task_handle);
        }
        break;                   
    default:
        break;
    }

    // 安全停机 
    // 调整大小
    if(remote_data->PIT < 30)
    {
        motor_left_bottom.speed = 0;
        motor_left_top.speed = 0;
        motor_right_bottom.speed = 0;
        motor_right_top.speed = 0;
    }

    // 判断极性
    // if(motor_left_top.speed > 100)
    // {
    //     motor_left_top.speed = 100;
    // }

    // if(motor_left_bottom.speed > 100)
    // {
    //     motor_left_bottom.speed = 100;
    // }

    // if(motor_right_top.speed > 100)
    // {
    //     motor_right_top.speed = 100;
    // }

    // if(motor_right_bottom.speed > 100)
    // {
    //     motor_right_bottom.speed = 100;
    // }


    // 设置电机转速
    Int_Motor_Set_Speed(&motor_left_bottom);
    Int_Motor_Set_Speed(&motor_left_top);
    Int_Motor_Set_Speed(&motor_right_bottom);
    Int_Motor_Set_Speed(&motor_right_top);
}


void App_Flight_Get_Gyro_Acc(Gyro_Acc_Struct *gyro_acc)
{
    taskENTER_CRITICAL();
    Int_MPU6050_Read(gyro_acc);
    taskEXIT_CRITICAL();

    // 角速度使用一阶低通滤波
    gyro_acc->gyro.x = Com_Filter_LowPass(gyro_acc->gyro.x, last_gyro.x);
    gyro_acc->gyro.y = Com_Filter_LowPass(gyro_acc->gyro.y, last_gyro.y);
    gyro_acc->gyro.z = Com_Filter_LowPass(gyro_acc->gyro.z, last_gyro.z);
    last_gyro.x = gyro_acc->gyro.x;

    // 加速度使用卡尔曼滤波
    gyro_acc->acc.x = Com_Filter_KalmanFilter(&kfs[0], gyro_acc->acc.x);
    gyro_acc->acc.y = Com_Filter_KalmanFilter(&kfs[1], gyro_acc->acc.y);
    gyro_acc->acc.z = Com_Filter_KalmanFilter(&kfs[2], gyro_acc->acc.z);
}


void App_Flight_Get_EulerAngle(Gyro_Acc_Struct *gyro_acc, EulerAngle_Struct *euler_angle, float dt)
{
    // 使用移植函数获取欧拉角
    Com_IMU_GetEulerAngle(gyro_acc, euler_angle, dt);
}


void App_Flight_PID_Calculate(Gyro_Acc_Struct *gyro_acc, EulerAngle_Struct *euler_angle, Remote_Struct *remote_data, float dt)
{
    // 对于PID计算
    // 目标角度，测量角度，测量角速度是自变量，需要用户传递
    // kp,ki,kd，是常量系数，需要提前定义
    // 因变量，最终内环PID的output

    // 俯仰角
    // (remote_data->PIT - 500) * 0.02 限定摇杆控制俯仰角最大值为10°
    pid_pitch.desire = (remote_data->PIT - 500) * 0.02;
    pid_pitch.measure = euler_angle->pitch;
    pid_gyro_y.measure = gyro_acc->gyro.y * Gyro_G;
    Com_PID_Cascade(&pid_pitch, &pid_gyro_y, dt);

    // 横滚角
    pid_roll.desire = (remote_data->ROL - 500) * 0.02;
    pid_roll.measure = euler_angle->roll;
    pid_gyro_x.measure = gyro_acc->gyro.x * Gyro_G;
    Com_PID_Cascade(&pid_roll, &pid_gyro_x, dt);

    // 偏航角
    pid_yaw.desire = (remote_data->YAW - 500) * 0.02;
    pid_yaw.measure = euler_angle->yaw;
    pid_gyro_z.measure = gyro_acc->gyro.z * Gyro_G;
    Com_PID_Cascade(&pid_yaw, &pid_gyro_z, dt);
}


uint16_t last_flight_height = 0;
float last_speed_z = 0;
float static_acc_z = 0.0;

void App_Flight_Fix_Height_PID(uint16_t flight_height, uint16_t fix_height, float dt)
{
    // 传递参数，外环目标值和测量值 内环测量值
    // 外环目标值 fix_height  测量值：flight_height
    pid_height.desire = fix_height;
    pid_height.measure = flight_height;

    // 内环测量值：当前的Z轴速度 
    
    // 高度微分
    float speed_z1 = flight_height - last_flight_height / dt;
    last_flight_height = flight_height;

    // 加速度积分 v1 = v0 + a * t
    float acc_z = Com_IMU_GetNormAccZ() - static_acc_z;
    float speed_z2 = last_speed_z + acc_z * dt;

    // 混合算法
    pid_z_speed.measure = speed_z1 * 0.1 + speed_z2 * 0.9;
    last_speed_z = pid_z_speed.measure;

    // 进行PID计算
    Com_PID_Cascade(&pid_height, &pid_z_speed, dt);
}

