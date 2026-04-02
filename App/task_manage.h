#ifndef __TASK_MANAGE_H
#define __TASK_MANAGE_H


#include "stm32f1xx_hal.h"
#include "module.h"


#define ELECTRICALMETER_TASK_PERIOD_MS    2000   // 电表任务指令周期
#define PIPEAIRVELOCITY_TASK_PERIOD_MS    2000   // 管道风速任务指令周期
#define TEMPERATURE_TASK_PERIOD_MS        2000   // 温度传感器任务指令周期
#define HUMIDITY_TASK_PERIOD_MS           1000   // 湿度传感器任务指令周期
#define UPPER_COMPUTER_SV_TASK_PERIOD_MS  300    // 上位机sv设定值任务指令周期
#define MAX_RETRY                         3      // 上位机sv设定值任务最大重试次数
#define DEVICE_SOFTWARE_RESET_TASK_PERIOD_MS 7200000  // 设备软件复位任务指令周期（2小时）

typedef enum {                                    // 上位机sv设定值状态枚举
UPPER_COMPUTER_SV_IDLE = 0,                       // 空闲状态
UPPER_COMPUTER_SV_RETRYING,                       // 重试设定值状态
}upper_computer_sv_state_t;


void task_tick_init(void);

void task_module_stream_init(void);

uint32_t task_get_electrical_Meter_tick(void);

uint32_t task_get_pipe_air_velocity_tick(void);

uint32_t task_get_temperature_tick(void);

uint32_t task_get_humidity_tick(void);

uint32_t task_get_device_software_reset_tick(void);

uint32_t task_get_upper_computer_sv_tick(void);

void task_set_electrical_Meter_tick(uint32_t tick);

void task_set_pipe_air_velocity_tick(uint32_t tick);

void task_set_temperature_tick(uint32_t tick);

void task_set_humidity_tick(uint32_t tick);

void task_set_device_software_reset_tick(uint32_t tick);

void task_set_upper_computer_sv_tick(uint32_t tick);


// 任务接口
void task_stream_service(void);

void task_update_data_electrical_meter_command(void);

void task_update_data_pipe_air_velocity(void);

void task_update_data_temperature(void);

void task_update_data_humidity(void);

void task_update_data_upper_computer_sv(uint16_t sv, bool update);

void task_control_electrical_meter(uint16_t devNo, uint16_t operation);

void task_set_sv_temperature(uint16_t sv);

void task_get_data_electrical_meter(uint16_t devNo, uint16_t *v, uint16_t *i, uint16_t *p);

void task_get_data_wind_speed(uint16_t *wind_speed);

void task_get_data_humidity(uint16_t *humidity, uint16_t *temperature);

void task_get_data_temperature(uint16_t *pv, uint16_t *sv);

uint16_t task_get_revised_sv_data(void);

void task_get_sensor_data(void);

#endif


