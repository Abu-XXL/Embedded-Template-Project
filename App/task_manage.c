#include "task_manage.h"
#include "stream.h"


// 任务时间戳
static uint32_t ElectricalMeter_Task_Tick;
static uint32_t PipeAirVelocity_Task_Tick;
static uint32_t Temperature_Task_Tick;
static uint32_t Data_Task_Tick;

// 任务时间戳初始化
void task_tick_init(void)
{
  ElectricalMeter_Task_Tick = HAL_GetTick();
  PipeAirVelocity_Task_Tick = HAL_GetTick();
  Temperature_Task_Tick = HAL_GetTick();
  Data_Task_Tick = HAL_GetTick();
}

// 模块通信初始化
void task_module_stream_init(void)
{
  // 初始化字节流
  stream_init(&huart3);

  // 注册并初始化设备 1
  temperature_ch_b_init(TEMPEATURE_CH_B_DEV_NO_1, STREAM_CHANNEL_USART3, TEMPEATURE_CH_B_DEV_ADDR_1);  // 温湿度传感器 - 串口一 - 485

  // TODO 其他传感器 ... ... 
}

uint32_t task_get_electrical_Meter_tick(void)
{
  return ElectricalMeter_Task_Tick;
}

uint32_t task_get_pipe_air_velocity_tick(void)
{
  return PipeAirVelocity_Task_Tick;
}

uint32_t task_get_temperature_tick(void)
{
  return Temperature_Task_Tick;
}

uint32_t task_get_data_tick(void)
{
  return Data_Task_Tick;
}

void task_set_electrical_Meter_tick(uint32_t tick)
{
  ElectricalMeter_Task_Tick = tick;
}

void task_set_pipe_air_velocity_tick(uint32_t tick)
{
  PipeAirVelocity_Task_Tick = tick;
}

void task_set_temperature_tick(uint32_t tick)
{
  Temperature_Task_Tick = tick;
}

void task_set_data_tick(uint32_t tick)
{
  Data_Task_Tick = tick;
}

// 调度通信通道的服务
void stream_service_task(void)
{
  stream_usart3_rx_process(&huart3);    // 解析 usart3 通道缓冲区数据到 485 总线 
  stream_usart3_tx_process(&huart3);    // 发送 usart3 通道缓冲区数据到 485 总线 
}

void electrical_meter_command_task(void)
{
  // TODO 电表任务 
}

void pipe_air_velocity_command_task(void)
{
  // TODO 管道风速任务 
}

void temperature_command_task(void)
{
  static uint16_t sv = 0;

  // 读取 [温度测量值][LED状态][温度设定值]
  temperature_ch_b_operational_cmd(TEMPEATURE_CH_B_DEV_ADDR_1, TEMPEATURE_CH_B_CMD_READ_REG, TEMPERATURE_CH_B_ADDR_PV,TEMPERATURE_CH_B_READ_REG_LENGTH);

  // 写寄存数据 
  temperature_ch_b_operational_cmd(TEMPEATURE_CH_B_DEV_ADDR_1, TEMPEATURE_CH_B_CMD_WRITE_REG, TEMPERATURE_CH_B_ADDR_SV, sv);

  if (sv < 30) {
    sv++;
  } else {
    sv = 0;
  } 
}

void data_updata_task(uint16_t *pv, uint16_t *sv)
{
  // 读取数据上报
  temperature_ch_b_get_state(TEMPEATURE_CH_B_DEV_NO_1, TEMPERATURE_CH_B_ADDR_PV, pv,sizeof(*pv));
  temperature_ch_b_get_state(TEMPEATURE_CH_B_DEV_NO_1, TEMPERATURE_CH_B_ADDR_SV, sv,sizeof(*sv));
}

