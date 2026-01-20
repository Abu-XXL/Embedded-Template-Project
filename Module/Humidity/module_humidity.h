#ifndef __MODULE_HUMIDITY_H
#define __MODULE_HUMIDITY_H

#include "stream.h"


#define HUMIDITY_RS_WS_N01_9TH_CRC_LENGTH             2  // Modbus 校验位字节数
#define HUMIDITY_RS_WS_N01_9TH_READ_REG_LENGTH        2  // 读取寄存器长度
#define HUMIDITY_RS_WS_N01_9TH_WRITE_REG_LENGTH       0  // 写寄存器长度
#define HUMIDITY_RS_WS_N01_9TH_RECV_DATA_BUFF_LENGTH  64 // 缓冲接收区最大长度 - 设备应答帧最长 15 字节
#define HUMIDITY_RS_WS_N01_9TH_DEVICE_MAX             4  // 最大设备数量


typedef enum {
    HUMIDITY_RS_WS_N01_9TH_CMD_READ_REG  = 0x03,         // 读寄存器功能码
    HUMIDITY_RS_WS_N01_9TH_CMD_WRITE_REG = 0x06          // 写寄存器功能码
} humidity_rs_ws_n01_9th_cmd_t;

typedef enum {
    HUMIDITY_RS_WS_N01_9TH_DEV_NO_1 = 0,                 // 设备 1 号
    // ... ... 
} humidity_rs_ws_n01_9th_dev_no_t;

typedef enum {
    HUMIDITY_RS_WS_N01_9TH_DEV_ADDR_1 = 0x05,            // 设备1 地址 
    // ... ... 
} humidity_rs_ws_n01_9th_dev_addr_t;

typedef enum {
  RS_WS_N01_9TH_ADDR_HUMIDITY               = 0x0000,     // 湿度实时值（扩大10倍）
  RS_WS_N01_9TH_ADDR_TEMPERATURE            = 0x0001,     // 温度实时值（扩大10倍）
  RS_WS_N01_9TH_ADDR_TEMPERATURE_CALIB      = 0x0050,     // 温度校准值 整数（扩大10倍）
  RS_WS_N01_9TH_ADDR_HUMIDITY_CALIB         = 0x0051,     // 温度校准值 整数（扩大10倍）
  RS_WS_N01_9TH_ADDR_DEV_ADDR_CODE          = 0x07D0,     // 设备地址码（1~254，出厂默认0x01）
  RS_WS_N01_9TH_ADDR_DEV_BAUD_RATE          = 0x07D1      // 设备波特率（0-2400 1-4800 2-9600 3-19200 4-38400 5-57600 6-115200 7-1200）
} humidity_rs_ws_n01_9th_reg_addr_t;

typedef enum {
    HUMIDITY_RS_WS_N01_9TH_RX_STATE_WAIT_ADDRESS = 0,   // 等待接收地址码（1B），帧起始，匹配设备地址后进入功能码状态
    HUMIDITY_RS_WS_N01_9TH_RX_STATE_WAIT_FUNCTION,      // 等待接收功能码（1B），根据功能码决定进入读应答或写应答状态链

    // 读寄存器应答帧解析状态 
    HUMIDITY_RS_WS_N01_9TH_RX_STATE_READ_WAIT_LEN,      // 已接收地址码 + 功能码，等待接收返回有效数据字节数（1B）
    HUMIDITY_RS_WS_N01_9TH_RX_STATE_READ_RECV_DATA,     // 已知数据长度，持续接收有效数据区（N 字节），直到数据接收完成

    // 写寄存器应答帧解析状态
    HUMIDITY_RS_WS_N01_9TH_RX_STATE_WRITE_RECV_REG_H,   // 已接收地址码+功能码，等待接收寄存器地址高字节（1B）
    HUMIDITY_RS_WS_N01_9TH_RX_STATE_WRITE_RECV_REG_L,   // 等待接收寄存器地址低字节（1B）
    HUMIDITY_RS_WS_N01_9TH_RX_STATE_WRITE_RECV_DATA_H,  // 已接收寄存器地址，等待接收寄存器数据高字节（1B）
    HUMIDITY_RS_WS_N01_9TH_RX_STATE_WRITE_RECV_DATA_L,  // 等待接收寄存器数据低字节（1B）

    // CRC 校验阶段 
    HUMIDITY_RS_WS_N01_9TH_RX_STATE_RECV_CRC_LOW,       // 数据区接收完成，等待接收 CRC 校验码低字节（1B）
    HUMIDITY_RS_WS_N01_9TH_RX_STATE_RECV_CRC_HIGH       // 等待接收 CRC 校验码高字节（1B），接收完成后进行 CRC 校验并处理帧
} humidity_rs_ws_n01_9th_rx_state_t;

                   
#pragma pack(1)
typedef struct
{
    uint8_t devAddr;          // 地址码
    uint8_t cmd;              // 功能码
    uint16_t regAddr;         // 寄存器地址
    uint16_t regLen;          // 寄存器数据长度
    uint8_t crc_low;          // 校验码低位
    uint8_t crc_high;         // 校验码高位
} humidity_rs_ws_n01_9th_tx_frame_t;

typedef struct {
    int16_t humidity;         // 当前湿度
    int16_t temperature;      // 当前温度
} humidity_rs_ws_n01_9th_data_t;

typedef struct {                    // 回收报文格式: [地址码: 1][功能码: 1 ][有效数据字节数: 1][有效数据: N][CRC: 2]
    uint8_t state;                  // 状态机当前状态
    uint8_t buffer[HUMIDITY_RS_WS_N01_9TH_RECV_DATA_BUFF_LENGTH];
    uint8_t length;                 // 当前缓冲长度
    uint8_t expected_length;        // 返回有效字节数 - 从地址码开始,到 CRC 结束
    uint8_t last_function_code;     // 当前帧功能码 - 读寄存器 or 写寄存器
    humidity_rs_ws_n01_9th_data_t data;   // 封装目标数据
} humidity_rs_ws_n01_9th_context_t;
#pragma pack()


void humidity_rs_ws_n01_9th_init(uint8_t device_index, stream_channel_t dev_channel, uint8_t dev_addr);

void humidity_rs_ws_n01_9th_get_data(humidity_rs_ws_n01_9th_dev_no_t devNo, humidity_rs_ws_n01_9th_reg_addr_t regAddr, void* out_buf, uint16_t len);

void humidity_rs_ws_n01_9th_operational_cmd(humidity_rs_ws_n01_9th_dev_addr_t devAddr, humidity_rs_ws_n01_9th_cmd_t cmd, humidity_rs_ws_n01_9th_reg_addr_t regAddr, uint16_t regLen);


#endif


