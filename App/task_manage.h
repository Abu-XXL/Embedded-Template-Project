#ifndef __TASK_MANAGE_H
#define __TASK_MANAGE_H


#include "stm32f1xx_hal.h"
#include "module.h"


#define ELECTRICALMETER_TASK_PERIOD_MS  500   // 电表任务指令周期
#define PIPEAIRVELOCITY_TASK_PERIOD_MS  500   // 管道风速任务指令周期
#define TEMPERATURE_TASK_PERIOD_MS      500   // 温度传感器任务指令周期
#define DATA_TASK_PERIOD_MS             1000   // 温度传感器任务指令周期


void task_tick_init(void);

void task_module_stream_init(void);

uint32_t task_get_electrical_Meter_tick(void);

uint32_t task_get_pipe_air_velocity_tick(void);

uint32_t task_get_temperature_tick(void);

uint32_t task_get_data_tick(void);

void task_set_electrical_Meter_tick(uint32_t tick);

void task_set_pipe_air_velocity_tick(uint32_t tick);

void task_set_temperature_tick(uint32_t tick);

void task_set_data_tick(uint32_t tick);


// 任务接口
void stream_service_task(void);

void electrical_meter_command_task(void);

void pipe_air_velocity_command_task(void);

void temperature_command_task(void);

void data_updata_task(uint16_t *pv, uint16_t *sv);

#endif


