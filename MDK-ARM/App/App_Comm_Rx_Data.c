#include "App_Comm_Rx_Data.h"


uint8_t rx_data_buff[TX_PLOAD_WIDTH];
uint16_t count = 0;
uint32_t last_tick = 0;
uint32_t max_start_tick = 0;
uint32_t min_start_tick = 0;

extern uint16_t flight_height;
extern uint16_t fix_height;
extern float static_acc_z;

Com_Status App_Comm_Rx_Data(Remote_Struct *remote_data)
{
    // 1.接收原始数据
    uint8_t is_Received = Int_SI24R1_RxPacket(rx_data_buff);

    // 判断数据是否接受成功
    if(is_Received != 0)
    {
        return COM_ERROR;
    }

    // 2.进行唯一性校验
    if(rx_data_buff[0] != FRAME0 || rx_data_buff[1] != FRAME1 || rx_data_buff[2] != FRAME2)
    {
        return COM_ERROR;
    }

    // 3. 进行校验和判断
    uint32_t check_sum = 0;
    for(uint8_t i = 0; i < 13; i++)
    {
        check_sum += rx_data_buff[i];
    }

    // 拼接后四位
    uint32_t receive_check_sum = rx_data_buff[13] | (rx_data_buff[14] << 8) | (rx_data_buff[15] << 16) | (rx_data_buff[16] << 24);

    if(check_sum != receive_check_sum)
    {
        return COM_ERROR;
    }

    // 4. 解析数据
    remote_data->THR = rx_data_buff[3] | (rx_data_buff[4] << 8);
    remote_data->YAW = rx_data_buff[5] | (rx_data_buff[6] << 8);
    remote_data->PIT = rx_data_buff[7] | (rx_data_buff[8] << 8);
    remote_data->ROL = rx_data_buff[9] | (rx_data_buff[10] << 8);
    remote_data->FIX_HEIGHT = rx_data_buff[11];
    remote_data->SHUT_DOWN = rx_data_buff[12];

    // debug_printfln("THR: %d, YAW: %d, PIT: %d, ROL: %d", remote_data->THR, remote_data->YAW, remote_data->PIT, remote_data->ROL);
    // debug_printfln("FIX_HEIGHT: %d, SHUT_DOWN: %d", remote_data->FIX_HEIGHT, remote_data->SHUT_DOWN);

    return COM_OK;

}


/**
 * 1.收到一条正确的数据，就是连接成功
 * 2.多次连续收不到正确的数据，才是连接失败
 */
void App_Comm_Rx_Handle_Connect(Com_Status isReceived, Remote_Status *remote_status)
{
    // if (isReceived == COM_OK)
    // {
    //     *remote_status = CONNECTED;
    //     count = 0;
    // }
    // else if(isReceived == COM_ERROR)
    // {
    //     count++;
    //     if(count > 100)
    //     {
    //         count = 100;
    //         *remote_status = DISCONNECTED;
    //     }
    // }


    // 第二种写法
    if(isReceived == COM_OK)
    {
        *remote_status = CONNECTED;
        last_tick = xTaskGetTickCount();
    }
    else if(isReceived == COM_ERROR)
    {
        if(xTaskGetTickCount() - last_tick > 600)
        {
            *remote_status = DISCONNECTED;
        }
    }

}


// 判断解锁逻辑
// 油门拉最高1s，拉最低1s，执行上锁
// 解锁状态最终一定是静止的，解锁完成的瞬间，油门要为0
// 油门状态机
Com_Status App_Comm_Unlock(Remote_Struct *remote_data, Thr_Status *thr_status)
{
    switch (*thr_status)
    {
    case FREE:
        if(remote_data->THR >= 900)
        {
            *thr_status = MAX;
            // 进入MAX的时间
            max_start_tick = xTaskGetTickCount();
        }
        break;
    case MAX:
        if(remote_data->THR < 900)
        {
            // 退出MAX的时间
            if(xTaskGetTickCount() - max_start_tick >= 1000)
            {
                *thr_status = LEAVE_MAX;
            }
            else
            {
                *thr_status = FREE;
            }            
        }
        break;
    case LEAVE_MAX:
        if(remote_data->THR <= 100)
        {
            *thr_status = MIN;
            // 进入MIN的时间
            min_start_tick = xTaskGetTickCount();
        }
        break;
    case MIN:
        // 先判断解锁
        if(xTaskGetTickCount() - min_start_tick <= 1000)
        {
            if(remote_data->THR > 100)
            {
                // 解锁失败
                *thr_status = FREE;
            }
        }
        else
        {
            // 解锁成功
            *thr_status = UNLOCK;
        }
        break;            
    default:
        break;
    }

    if(*thr_status == UNLOCK)
    {
        return COM_OK;
    }
    else
    {
        return COM_ERROR;
    }
}


/**
 * 标准状态机函数，要求整个函数在高速循环调用
 * 1.Flight_Statu，状态机本体
 * 2.不同的状态切换条件
 */
void App_Comm_Rx_Handle_Flight(Remote_Status remote_status, Remote_Struct *remote_data, Flight_Status *flight_status, Thr_Status *thr_status)
{
    switch (*flight_status)
    {
    case IDLE:
        // 每一个分支，只需要写之出去的箭头
        // 在连接成功的情况下：触发解锁条件，进入NORMAL状态
        if(remote_status == CONNECTED)
        {
            if(App_Comm_Unlock(remote_data, thr_status) == COM_OK)
            {
                *flight_status = NORMAL;
                static_acc_z = Com_IMU_GetNormAccZ();
            }
        }
        break;

    case NORMAL:
        if(remote_status == CONNECTED)
        {
            if(remote_data->FIX_HEIGHT == 1)
            {
                // 进入定高
                *flight_status = FIX_HIGHT;
                // 记录当前高度
                fix_height = flight_height;
            }
        }
        else
        {
            // 失联进入故障
            *flight_status = FAULT;
        }
            
        break;
    case FIX_HIGHT:
        if(remote_status == CONNECTED)
        {
            // 退出定高状态
            if(remote_data->FIX_HEIGHT == 1)
            {
                // 进入正常
                *flight_status = NORMAL;
            }
        }
        else
        {
            // 失联进入故障
            *flight_status = FAULT;
        }
        break;
    case FAULT:
        // 等待降落的逻辑，在飞控任务中
        // 本身是Comm_task,等待任务通知
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        // 最终进入到加锁的空闲状态
        *flight_status = IDLE;
        *thr_status = FREE;
        break;
    default:
        break;
    }
}


