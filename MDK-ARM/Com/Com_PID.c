#include "Com_PID.h"


void Com_PID_Calculate(PID_Struct *pid, float dt)
{
    // 计算角度误差
    float error = pid->measure - pid->desire;

    // 计算积分部分
    pid->integral += error * dt;

    // 计算微分部分
    float der = (error -pid->last_error) / dt;
    pid->last_error = error;

    pid->output = pid->kp * error + pid->ki * pid->integral + pid->kd * der;
}


void Com_PID_Cascade(PID_Struct *outer, PID_Struct *inner, float dt)
{
    // 先计算外环
    Com_PID_Calculate(outer, dt);
    // 外环的输出值等于内环的目标值    
    inner->desire = outer->output;
    // 计算内环
    Com_PID_Calculate(inner, dt);
}


