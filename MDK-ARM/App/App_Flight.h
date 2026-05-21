#ifndef __APP_FLIGHT_H
#define __APP_FLIGHT_H

#include "Int_motor.h"
#include "Com_types.h"
#include "FreeRTOS.h"
#include "task.h"
#include "Int_MPU6050.h"
#include "Com_Filter.h"
#include "Com_IMU.h"
#include "Com_PID.h"

#define LIMIT(a, min, max) (a < min ? min : (a > max ? max : a))

// 根据飞行状态和接受的数据，设置电机转速
void App_Flight_Set_Speed(Flight_Status flight_status, Remote_Struct *remote_data);

// 获取陀螺仪数据
void App_Flight_Get_Gyro_Acc(Gyro_Acc_Struct *gyro_acc);

// 获取欧拉角
void App_Flight_Get_EulerAngle(Gyro_Acc_Struct *gyro_acc, EulerAngle_Struct *euler_angle, float dt);

// 进行PID计算
void App_Flight_PID_Calculate(Gyro_Acc_Struct *gyro_acc, EulerAngle_Struct *euler_angle, Remote_Struct *remote_data, float dt);

// 进行高度PID计算
void App_Flight_Fix_Height_PID(uint16_t flight_height, uint16_t fix_height, float dt);

#endif

