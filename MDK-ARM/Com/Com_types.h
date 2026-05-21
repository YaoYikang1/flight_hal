#ifndef __COM_TYPES_H__
#define __COM_TYPES_H__

#include "gpio.h"


typedef enum
{
    COM_OK,
    COM_ERROR
} Com_Status;

// 电机结构体
typedef struct
{
    TIM_HandleTypeDef *htim; 
    uint32_t channel; 
    int16_t speed;
} Motor_Struct;

// LED灯结构体
typedef struct
{
    GPIO_TypeDef *port;
    uint16_t pin;
    uint32_t last_tick;
} LED_Struct;

// 遥控状态
typedef enum
{
    DISCONNECTED,
    CONNECTED
} Remote_Status;

// 飞行状态
typedef enum
{
    IDLE,
    NORMAL,
    FIX_HIGHT,
    FAULT
} Flight_Status;

// 遥控数据
// 参数有正有负
typedef struct
{
    int16_t THR;
    int16_t YAW;
    int16_t PIT;
    int16_t ROL;
    uint8_t FIX_HEIGHT;
    uint8_t SHUT_DOWN;
} Remote_Struct;


// 油门状态
typedef enum
{
    FREE,
    MAX,
    LEAVE_MAX,
    MIN,
    UNLOCK
} Thr_Status;


typedef struct
{
    int16_t x;
    int16_t y;
    int16_t z;
} Gyro_Struct;

typedef struct
{
    int16_t x;
    int16_t y;
    int16_t z;
} Acc_Struct;

typedef struct
{
    Gyro_Struct gyro;
    Acc_Struct acc;
} Gyro_Acc_Struct;

typedef struct
{
    float yaw;
    float pitch;
    float roll;
} EulerAngle_Struct;


#endif /* __COM_TYPES_H__ */

