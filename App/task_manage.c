#include "task_manage.h"
#include "stream.h"


// 任务时间戳
static uint32_t ElectricalMeter_Task_Tick;
static uint32_t PipeAirVelocity_Task_Tick;
static uint32_t Temperature_Task_Tick;
static uint32_t Humidity_Task_Tick;
static uint32_t Device_Software_Reset_Task_Tick;
static uint32_t Upper_Computer_Sv_Task_Tick;


// 定时任务时间戳初始化
void task_tick_init(void)
{
  ElectricalMeter_Task_Tick = HAL_GetTick();
  PipeAirVelocity_Task_Tick = HAL_GetTick();
  Temperature_Task_Tick = HAL_GetTick();
  Humidity_Task_Tick = HAL_GetTick();
  Device_Software_Reset_Task_Tick = HAL_GetTick();
  Upper_Computer_Sv_Task_Tick = HAL_GetTick();
}

// 模块通信初始化
void task_module_stream_init(void)
{
  // 初始化字节流
  stream_init(&huart3);

  // 注册并初始化 串口三 485 温度传感器 
  temperature_ch_b_init(TEMPEATURE_CH_B_DEV_NO_1, STREAM_CHANNEL_USART3, TEMPEATURE_CH_B_DEV_ADDR_1); 

  // 注册并初始化 串口三 485 管道风速传感器 
  wind_speed_rs_fs_n01_9th_init(WIND_SPEED_RS_FS_N01_9TH_DEV_NO_1, STREAM_CHANNEL_USART3, WIND_SPEED_RS_FS_N01_9TH_DEV_ADDR_1);

  // 注册并初始化 串口三 485 湿度传感器 
  humidity_rs_ws_n01_9th_init(HUMIDITY_RS_WS_N01_9TH_DEV_NO_1, STREAM_CHANNEL_USART3, HUMIDITY_RS_WS_N01_9TH_DEV_ADDR_1);
  
  // 注册并初始化 串口三 485 支管排风扇电表传感器
  electrical_meter_dds_init(ELECTRICAL_METER_DDS_DEV_NO_1, STREAM_CHANNEL_USART3,  ELECTRICAL_METER_DDS_DEV_ADDR_1);
  
  // 注册并初始化 串口三 485 总管采样电表传感器
  electrical_meter_dds_init(ELECTRICAL_METER_DDS_DEV_NO_2, STREAM_CHANNEL_USART3, ELECTRICAL_METER_DDS_DEV_ADDR_2);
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

uint32_t task_get_humidity_tick(void)
{
  return Humidity_Task_Tick;
}

uint32_t task_get_device_software_reset_tick(void)
{
  return Device_Software_Reset_Task_Tick;
}

uint32_t task_get_upper_computer_sv_tick(void)
{
  return Upper_Computer_Sv_Task_Tick;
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

void task_set_humidity_tick(uint32_t tick)
{
  Humidity_Task_Tick = tick;
}

void task_set_device_software_reset_tick(uint32_t tick)
{
  Device_Software_Reset_Task_Tick = tick;
}

void task_set_upper_computer_sv_tick(uint32_t tick)
{
  Upper_Computer_Sv_Task_Tick = tick;
}

// 调度通信通道的服务
void task_stream_service(void)
{
  stream_usart3_rx_process(&huart3);    // 解析 usart3 通道缓冲区数据到 485 总线 
  stream_usart3_tx_process(&huart3);    // 发送 usart3 通道缓冲区数据到 485 总线 
}

// 更新电表传感器数据
void task_update_data_electrical_meter_command(void)
{
  // 读取 电表分支排风扇 [电压][电流][功率]
  electrical_meter_dds_operational_read_cmd( 
    ELECTRICAL_METER_DDS_DEV_ADDR_1, 
    ELECTRICAL_METER_DDS_CMD_READ_REG, 
    ELECTRICAL_METER_DDS_ADDR_V, 
    ELECTRICAL_METER_DDS_READ_REG_LENGTH
  );
  // 读取 电表总管采样 [电压][电流][功率]
  electrical_meter_dds_operational_read_cmd( 
    ELECTRICAL_METER_DDS_DEV_ADDR_2, 
    ELECTRICAL_METER_DDS_CMD_READ_REG, 
    ELECTRICAL_METER_DDS_ADDR_V, 
    ELECTRICAL_METER_DDS_READ_REG_LENGTH
  );
}

// 更新管道风速传感器数据
void task_update_data_pipe_air_velocity(void)
{
  // 读取 [当前风速值]
  wind_speed_rs_fs_n01_9th_operational_cmd(
    WIND_SPEED_RS_FS_N01_9TH_DEV_ADDR_1, 
    WIND_SPEED_RS_FS_N01_9TH_CMD_READ_REG, 
    RS_FS_N01_9TH_ADDR_WIND_SPEED, 
    WIND_SPEED_RS_FS_N01_9TH_READ_REG_LENGTH
  );
}

// 更新温度传感器数据 - PV、SV
void task_update_data_temperature(void)
{
  // 读取 [温度测量值][LED状态][温度设定值]
  temperature_ch_b_operational_cmd(
    TEMPEATURE_CH_B_DEV_ADDR_1, 
    TEMPEATURE_CH_B_CMD_READ_REG, 
    TEMPERATURE_CH_B_ADDR_PV,
    TEMPERATURE_CH_B_READ_REG_LENGTH
  );
}

void task_update_data_humidity(void)
{
  // 读取 [温度测量值][LED状态][温度设定值]
  humidity_rs_ws_n01_9th_operational_cmd(
    HUMIDITY_RS_WS_N01_9TH_DEV_ADDR_1, 
    HUMIDITY_RS_WS_N01_9TH_CMD_READ_REG, 
    RS_WS_N01_9TH_ADDR_HUMIDITY,
    HUMIDITY_RS_WS_N01_9TH_READ_REG_LENGTH
  );
}

void task_update_data_upper_computer_sv(uint16_t sv, bool update)
{
  // 上位机sv设定值状态机
  static upper_computer_sv_state_t g_sv_state = UPPER_COMPUTER_SV_IDLE;
  static uint8_t retry_count = 0;
  static uint16_t re_sv_val = 0xffff;

  if(update == true)
  {// 收到新的设定值，直接更新并重置状态机
    re_sv_val = sv;
    retry_count = 0;
    task_set_upper_computer_sv_tick(HAL_GetTick());       // 更新时间戳
    g_sv_state = UPPER_COMPUTER_SV_RETRYING;
    return;
  }
  switch (g_sv_state)
  {
    case UPPER_COMPUTER_SV_IDLE:
      // 空闲状态，无需操作
      break;

    case UPPER_COMPUTER_SV_RETRYING:
      if(HAL_GetTick() - task_get_upper_computer_sv_tick() >= UPPER_COMPUTER_SV_TASK_PERIOD_MS)
      {
        task_set_upper_computer_sv_tick(HAL_GetTick());
	      task_set_sv_temperature(re_sv_val);
	      retry_count++;
      }

      if(task_get_revised_sv_data() == re_sv_val)   // 重设成功，直接重置状态
      {
        retry_count = 0;
        re_sv_val = 0xffff;
        g_sv_state = UPPER_COMPUTER_SV_IDLE;
      }
      
      if (retry_count >= MAX_RETRY)                 // 超出最大次数，直接重置状态
      {
        retry_count = 0;
        re_sv_val = 0xffff;
        g_sv_state = UPPER_COMPUTER_SV_IDLE;
      }
    break;
    default:    // 其他情况，直接重置
      retry_count = 0;
      re_sv_val = 0xffff;
      g_sv_state = UPPER_COMPUTER_SV_IDLE;
    break;
  }
}

// 控制电表开关
void task_control_electrical_meter(uint16_t devNo, uint16_t operation)
{
  switch (devNo)
  {
  case ELECTRICAL_METER_DDS_DEV_NO_1:  // 电表设备一号 将 0x00 更换为设备号宏
    if(operation == 0x0001)
    {
      electrical_meter_dds_operational_write_cmd(ELECTRICAL_METER_DDS_DEV_ADDR_1, ELECTRICAL_METER_DDS_CMD_WRITE_REG, ELECTRICAL_METER_DDS_ADDR_SW, ELECTRICAL_METER_DDS_WRITE_REG_LENGTH, ELECTRICAL_METER_DDS_WRITE_NUM_BYTE, ELECTRICAL_METER_DDS_SW_ON_REG);
    }
    else if(operation == 0x0000)
    {
      electrical_meter_dds_operational_write_cmd(ELECTRICAL_METER_DDS_DEV_ADDR_1, ELECTRICAL_METER_DDS_CMD_WRITE_REG, ELECTRICAL_METER_DDS_ADDR_SW, ELECTRICAL_METER_DDS_WRITE_REG_LENGTH, ELECTRICAL_METER_DDS_WRITE_NUM_BYTE, ELECTRICAL_METER_DDS_SW_OUT_REG);
    }
    break;
  
  case ELECTRICAL_METER_DDS_DEV_NO_2:  // 电表设备二号 将 0x01 更换为设备号宏
    if(operation == 0x0001)
    {
      electrical_meter_dds_operational_write_cmd(ELECTRICAL_METER_DDS_DEV_ADDR_2, ELECTRICAL_METER_DDS_CMD_WRITE_REG, ELECTRICAL_METER_DDS_ADDR_SW, ELECTRICAL_METER_DDS_WRITE_REG_LENGTH, ELECTRICAL_METER_DDS_WRITE_NUM_BYTE, ELECTRICAL_METER_DDS_SW_ON_REG);
    }
    else if(operation == 0x0000)
    {
      electrical_meter_dds_operational_write_cmd(ELECTRICAL_METER_DDS_DEV_ADDR_2, ELECTRICAL_METER_DDS_CMD_WRITE_REG, ELECTRICAL_METER_DDS_ADDR_SW, ELECTRICAL_METER_DDS_WRITE_REG_LENGTH, ELECTRICAL_METER_DDS_WRITE_NUM_BYTE, ELECTRICAL_METER_DDS_SW_OUT_REG);
    }
    break;
  
  default:
    break;
  }
}

// 设定温控温度
void task_set_sv_temperature(uint16_t sv)
{
  temperature_ch_b_operational_cmd(TEMPEATURE_CH_B_DEV_ADDR_1, TEMPEATURE_CH_B_CMD_WRITE_REG, TEMPERATURE_CH_B_ADDR_SV, sv);
}

// 获取电表传感器数据
void task_get_data_electrical_meter(uint16_t devNo, uint16_t *v, uint16_t *i, uint16_t *p)
{
  switch (devNo)
  {
  case ELECTRICAL_METER_DDS_DEV_NO_1:
    electrical_meter_dds_get_data(ELECTRICAL_METER_DDS_DEV_NO_1,ELECTRICAL_METER_DDS_ADDR_V,v,sizeof(*v));
    electrical_meter_dds_get_data(ELECTRICAL_METER_DDS_DEV_NO_1,ELECTRICAL_METER_DDS_ADDR_I,i,sizeof(*i));
    electrical_meter_dds_get_data(ELECTRICAL_METER_DDS_DEV_NO_1,ELECTRICAL_METER_DDS_ADDR_P,p,sizeof(*p));
    break;

  case ELECTRICAL_METER_DDS_DEV_NO_2:
    electrical_meter_dds_get_data(ELECTRICAL_METER_DDS_DEV_NO_2,ELECTRICAL_METER_DDS_ADDR_V,v,sizeof(*v));
    electrical_meter_dds_get_data(ELECTRICAL_METER_DDS_DEV_NO_2,ELECTRICAL_METER_DDS_ADDR_I,i,sizeof(*i));
    electrical_meter_dds_get_data(ELECTRICAL_METER_DDS_DEV_NO_2,ELECTRICAL_METER_DDS_ADDR_P,p,sizeof(*p));
    break;
  
  default:
    break;
  }
}

// 获取管道风俗数据
void task_get_data_wind_speed(uint16_t *wind_speed)
{
  wind_speed_rs_fs_n01_9th_get_data(WIND_SPEED_RS_FS_N01_9TH_DEV_NO_1, RS_FS_N01_9TH_ADDR_WIND_SPEED, wind_speed,sizeof(*wind_speed));
}

// 获取湿度传感器数据
void task_get_data_humidity(uint16_t *humidity, uint16_t *temperature)
{
  humidity_rs_ws_n01_9th_get_data(HUMIDITY_RS_WS_N01_9TH_DEV_NO_1, RS_WS_N01_9TH_ADDR_HUMIDITY, humidity, sizeof(*humidity));
  humidity_rs_ws_n01_9th_get_data(HUMIDITY_RS_WS_N01_9TH_DEV_NO_1, RS_WS_N01_9TH_ADDR_TEMPERATURE, temperature, sizeof(*temperature));
}

// 获取温度传感器数据
void task_get_data_temperature(uint16_t *pv, uint16_t *sv)
{
  temperature_ch_b_get_data(TEMPEATURE_CH_B_DEV_NO_1, TEMPERATURE_CH_B_ADDR_PV, pv,sizeof(*pv));
  temperature_ch_b_get_data(TEMPEATURE_CH_B_DEV_NO_1, TEMPERATURE_CH_B_ADDR_SV, sv,sizeof(*sv));
}

// 仅获取sv的返回值
uint16_t task_get_revised_sv_data(void)
{
  uint16_t dummy_pv = 0;
  uint16_t sv = 0;
  task_get_data_temperature(&dummy_pv,&sv);
  return sv;
}

// 获取所有传感器数据
void task_get_sensor_data(void)
{
  // 采样总管温氧气湿度
  uint16_t humidity = 0,temperature = 0;
  task_get_data_humidity(&humidity, &temperature);
  
  // 风速
  uint16_t wind_speed = 0;
  task_get_data_wind_speed(&wind_speed);

  // 采样总管电压、采样总管电流、采样总管功率
  uint16_t main_v = 0, main_i = 0, main_p = 0;
  task_get_data_electrical_meter(ELECTRICAL_METER_DDS_DEV_NO_2, &main_v, &main_i, &main_p);

  // 采样支管电压、采样支管电流、采样支管功率
  uint16_t branch_v = 0, branch_i = 0, branch_p = 0;
  task_get_data_electrical_meter(ELECTRICAL_METER_DDS_DEV_NO_1, &branch_v, &branch_i, &branch_p);
  
  // 采样支管温度
  uint16_t pv = 0;
  // 采样支管温度设定值
  uint16_t sv = 0;
  task_get_data_temperature(&pv, &sv);

  // 输出
  printf("$01%04X%04X"
     "02%04X"
     "03%04X"
     "04%04X"
     "05%04X"
     "06%04X"
     "07%04X"
     "08%04X"
     "09%04X"
     "0A%04X&",
     humidity, temperature,    // 采样总管温氧气湿度
     wind_speed,      // 风速
     main_v,          // 采样总管电压
     main_i,          // 采样总管电流
     main_p,          // 采样总管功率
     branch_v,        // 采样支管电压
     branch_i,        // 采样支管电流
     branch_p,        // 采样支管功率
     pv,              // 采样支管温度
     sv);             // 采样总管温控设定值
}

