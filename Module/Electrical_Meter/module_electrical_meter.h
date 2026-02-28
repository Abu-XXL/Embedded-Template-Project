#ifndef __MODULE_ELECTRICAL_METER_H
#define __MODULE_ELECTRICAL_METER_H

#include "stream.h"

#define ELECTRICAL_METER_DDS_CRC_LENGTH             2  // Modbus 校验位字节数
#define ELECTRICAL_METER_DDS_READ_REG_LENGTH        9  // 读取寄存器长度
#define ELECTRICAL_METER_DDS_WRITE_REG_LENGTH       1  // 写寄存器长度
#define ELECTRICAL_METER_DDS_WRITE_NUM_BYTE         2  // 写字节数
#define ELECTRICAL_METER_DDS_RECV_DATA_BUFF_LENGTH  64 // 缓冲接收区最大长度 - DDS 型号设备应答帧最长 21 字节
#define ELECTRICAL_METER_DDS_DEVICE_MAX             4  // 最大设备数量

typedef enum {
    ELECTRICAL_METER_DDS_CMD_READ_REG  = 0x03,    // 读寄存器功能码
    ELECTRICAL_METER_DDS_CMD_WRITE_REG = 0x10     // 写寄存器功能码
} electrical_meter_dds_cmd_t;

typedef enum{
    ELECTRICAL_METER_DDS_SW_OUT_REG = 0xAAAA,   //拉闸寄存器值
    ELECTRICAL_METER_DDS_SW_ON_REG  = 0x5555    //合闸寄存器值
} electrical_meter_dds_sw_t;

typedef enum {
    ELECTRICAL_METER_DDS_DEV_NO_1 = 0,        // 设备1 电表支管道排风扇设备号 
    ELECTRICAL_METER_DDS_DEV_NO_2 = 1         // 设备2 电表总管道采样地址设备号 
} electrical_meter_dds_dev_no_t;

typedef enum {
    ELECTRICAL_METER_DDS_DEV_ADDR_1 = 0x02,   // 设备1 电表支管道排风扇设备地址 
    ELECTRICAL_METER_DDS_DEV_ADDR_2 = 0x03    // 设备2 电表总管道采样设备地址 
} electrical_meter_dds_dev_addr_t;

typedef enum {
    ELECTRICAL_METER_DDS_ADDR_V   = 0x0000,   // 电压
    ELECTRICAL_METER_DDS_ADDR_I   = 0x0003,   // 电流
    ELECTRICAL_METER_DDS_ADDR_P   = 0x0008,   // 总有功功率
    ELECTRICAL_METER_DDS_ADDR_SW  = 0x0010,   // 拉合闸操作
    ELECTRICAL_METER_DDS_ADDR_AR  = 0x0061,   // 仪表通讯地址
    ELECTRICAL_METER_DDS_ADDR_BR  = 0x0062,   // 通信波特率
    ELECTRICAL_METER_DDS_ADDR_DF  = 0x0063,   // 通讯数据格式
    ELECTRICAL_METER_DDS_ADDR_RS  = 0x0064    // 拉合闸命令状态
} electrical_meter_dds_reg_addr_t;

typedef enum {
    ELECTRICAL_METER_DDS_RX_STATE_WAIT_ADDRESS = 0,     // 等待接收地址码（1B），帧起始，匹配设备地址后进入功能码状态
    ELECTRICAL_METER_DDS_RX_STATE_WAIT_FUNCTION,        // 等待接收功能码（1B），根据功能码决定进入读应答或写应答状态链

    // 读寄存器应答帧解析状态 
    ELECTRICAL_METER_DDS_RX_STATE_READ_WAIT_LEN,        // 已接收地址码 + 功能码，等待接收返回有效数据字节数（1B）
    ELECTRICAL_METER_DDS_RX_STATE_READ_RECV_DATA,       // 已知数据长度，持续接收有效数据区（N 字节），直到数据接收完成

    // 写寄存器应答帧解析状态
    ELECTRICAL_METER_DDS_RX_STATE_WRITE_RECV_REG_H,     // 已接收地址码+功能码，等待接收寄存器地址高字节（1B）
    ELECTRICAL_METER_DDS_RX_STATE_WRITE_RECV_REG_L,     // 等待接收寄存器地址低字节（1B）
    ELECTRICAL_METER_DDS_RX_STATE_WRITE_RECV_NUMBER_H,  // 已接收寄存器地址，等待接收寄存器个数高字节（1B）
    ELECTRICAL_METER_DDS_RX_STATE_WRITE_RECV_NUMBER_L,  // 等待接收寄存器个数低字节（1B）

    // CRC 校验阶段 
    ELECTRICAL_METER_DDS_RX_STATE_RECV_CRC_LOW,         // 数据区接收完成，等待接收 CRC 校验码低字节（1B）
    ELECTRICAL_METER_DDS_RX_STATE_RECV_CRC_HIGH         // 等待接收 CRC 校验码高字节（1B），接收完成后进行 CRC 校验并处理帧
} electrical_meter_dds_rx_state_t;


#pragma pack(1)
typedef struct
{
    uint8_t devAddr;                // 地址码
    uint8_t cmd;                    // 功能码
    uint16_t regAddr;               // 寄存器地址
    uint16_t regLen;                // 寄存器数据长度
    uint8_t crc_low;                // 校验码低位
    uint8_t crc_high;               // 校验码高位
} electrical_meter_dds_tx_frame_t;

typedef struct {
    int16_t v;                      // 电压
    int16_t i;                      // 电流
    int16_t p;                      // 功率
} electrical_meter_dds_data_t;

typedef struct {                    // 回收报文格式: [地址码: 1][功能码: 1 ][有效数据字节数: 1][有效数据: N][CRC: 2]
    uint8_t state;                  // 状态机当前状态
    uint8_t buffer[ELECTRICAL_METER_DDS_RECV_DATA_BUFF_LENGTH];
    uint8_t length;                 // 当前缓冲长度
    uint8_t expected_length;        // 返回有效字节数 - 从地址码开始,到 CRC 结束
    uint8_t last_function_code;     // 当前帧功能码 - 读寄存器 or 写寄存器
    electrical_meter_dds_data_t data;   // 封装 fv/fi/... 的数据结构体
} electrical_meter_dds_context_t;
#pragma pack()


void electrical_meter_dds_init(uint8_t device_index, stream_channel_t dev_channel, uint8_t dev_addr);

void electrical_meter_dds_get_data(electrical_meter_dds_dev_no_t devNo, electrical_meter_dds_reg_addr_t regAddr, void* out_buf, uint16_t len);

void electrical_meter_dds_operational_read_cmd(electrical_meter_dds_dev_addr_t devAddr, electrical_meter_dds_cmd_t cmd, electrical_meter_dds_reg_addr_t regAddr, uint16_t regLen);

void electrical_meter_dds_operational_write_cmd(electrical_meter_dds_dev_addr_t devAddr, electrical_meter_dds_cmd_t cmd, electrical_meter_dds_reg_addr_t regAddr, uint16_t regLen, uint8_t numByte, electrical_meter_dds_sw_t sw);

#endif
