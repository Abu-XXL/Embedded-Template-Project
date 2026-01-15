#ifndef __MODULE_TEMPERATURE_H
#define __MODULE_TEMPERATURE_H

#include "stream.h"

#define TEMPERATURE_CH_B_CRC_LENGTH             2  // Modbus 校验位字节数
#define TEMPERATURE_CH_B_READ_REG_LENGTH        3  // 读取寄存器长度
#define TEMPERATURE_CH_B_WRITE_REG_LENGTH       1  // 写寄存器长度
#define TEMPERATURE_CH_B_RECV_DATA_BUFF_LENGTH  64 // 缓冲接收区最大长度 - CH-B 型号设备应答帧最长 51 字节
#define TEMPERATURE_CH_B_DEVICE_MAX             4  // 最大设备数量

typedef enum {
    TEMPEATURE_CH_B_CMD_READ_REG  = 0x03,    // 读寄存器功能码
    TEMPEATURE_CH_B_CMD_WRITE_REG = 0x06     // 写寄存器功能码
} temperature_ch_b_cmd_t;

typedef enum {
    TEMPEATURE_CH_B_DEV_NO_1 = 0,        // 设备1 地址 
    TEMPEATURE_CH_B_DEV_NO_2 = 1         // 设备2 地址 
} temperature_ch_b_dev_no_t;

typedef enum {
    TEMPEATURE_CH_B_DEV_ADDR_1 = 0x01,   // 设备1 地址 
    TEMPEATURE_CH_B_DEV_ADDR_2 = 0x02    // 设备2 地址 
} temperature_ch_b_dev_addr_t;

typedef enum {
    TEMPERATURE_CH_B_ADDR_PV    = 0x0000,   // 测量值
    TEMPERATURE_CH_B_ADDR_LED   = 0x0001,   // LED 显示状态
    TEMPERATURE_CH_B_ADDR_SV    = 0x0002,   // 设定值
    TEMPERATURE_CH_B_ADDR_OOT   = 0x0003,   // 输出百分比
    TEMPERATURE_CH_B_ADDR_AT    = 0x0004,   // 自整定开关
    TEMPERATURE_CH_B_ADDR_AL1   = 0x0005,   // 报警值 1
    TEMPERATURE_CH_B_ADDR_AL2   = 0x0006,   // 报警值 2
    TEMPERATURE_CH_B_ADDR_HY1   = 0x0007,   // 报警回差 1
    TEMPERATURE_CH_B_ADDR_HY2   = 0x0008,   // 报警回差 2
    TEMPERATURE_CH_B_ADDR_P     = 0x0009,   // 比例项
    TEMPERATURE_CH_B_ADDR_I     = 0x000A,   // 积分项
    TEMPERATURE_CH_B_ADDR_D     = 0x000B,   // 微分项
    TEMPERATURE_CH_B_ADDR_AR    = 0x000C,   // 积分过充抑制百分比
    TEMPERATURE_CH_B_ADDR_T     = 0x000D,   // 控制周期
    TEMPERATURE_CH_B_ADDR_PB    = 0x000E,   // 测量值修正
    TEMPERATURE_CH_B_ADDR_SC    = 0x000E,   // 测量值修正
    TEMPERATURE_CH_B_ADDR_HY    = 0x000F,   // 主控回差（ P == 0 时有效）
    TEMPERATURE_CH_B_ADDR_AL1T  = 0x0010,   // 报警方式 1
    TEMPERATURE_CH_B_ADDR_AL2T  = 0x0011,   // 报警方式 2
    TEMPERATURE_CH_B_ADDR_PC    = 0x0012,   // 输出2 比例项
    TEMPERATURE_CH_B_ADDR_TC    = 0x0013,   // 输出2 控制周期
    TEMPERATURE_CH_B_ADDR_DB    = 0x0014,   // 不感带
    TEMPERATURE_CH_B_ADDR_CTH   = 0x0015,   // 电流检出器输入
    TEMPERATURE_CH_B_ADDR_ACTNN = 0x0016    // 断线报警值
} temperature_ch_b_reg_addr_t;

typedef enum {
    TEMPERATURE_CH_B_RX_STATE_WAIT_ADDRESS = 0,   // 等待接收地址码（1B），帧起始，匹配设备地址后进入功能码状态
    TEMPERATURE_CH_B_RX_STATE_WAIT_FUNCTION,      // 等待接收功能码（1B），根据功能码决定进入读应答或写应答状态链

    // 读寄存器应答帧解析状态 
    TEMPERATURE_CH_B_RX_STATE_READ_WAIT_LEN,      // 已接收地址码 + 功能码，等待接收返回有效数据字节数（1B）
    TEMPERATURE_CH_B_RX_STATE_READ_RECV_DATA,     // 已知数据长度，持续接收有效数据区（N 字节），直到数据接收完成

    // 写寄存器应答帧解析状态
    TEMPERATURE_CH_B_RX_STATE_WRITE_RECV_REG_H,   // 已接收地址码+功能码，等待接收寄存器地址高字节（1B）
    TEMPERATURE_CH_B_RX_STATE_WRITE_RECV_REG_L,   // 等待接收寄存器地址低字节（1B）
    TEMPERATURE_CH_B_RX_STATE_WRITE_RECV_DATA_H,  // 已接收寄存器地址，等待接收寄存器数据高字节（1B）
    TEMPERATURE_CH_B_RX_STATE_WRITE_RECV_DATA_L,  // 等待接收寄存器数据低字节（1B）

    // CRC 校验阶段 
    TEMPERATURE_CH_B_RX_STATE_RECV_CRC_LOW,       // 数据区接收完成，等待接收 CRC 校验码低字节（1B）
    TEMPERATURE_CH_B_RX_STATE_RECV_CRC_HIGH       // 等待接收 CRC 校验码高字节（1B），接收完成后进行 CRC 校验并处理帧
} temperature_ch_b_rx_state_t;


#pragma pack(1)
typedef struct
{
    uint8_t devAddr;          // 地址码
    uint8_t cmd;              // 功能码
    uint16_t regAddr;         // 寄存器地址
    uint16_t regLen;          // 寄存器数据长度
    uint8_t crc_low;          // 校验码低位
    uint8_t crc_high;         // 校验码高位
} temperature_ch_b_tx_frame_t;

typedef struct {
    int16_t pv;               // 实际值
    int16_t sv;               // 设定值
} temperature_ch_b_data_t;

typedef struct {                    // 回收报文格式: [地址码: 1][功能码: 1 ][有效数据字节数: 1][有效数据: N][CRC: 2]
    uint8_t state;                  // 状态机当前状态
    uint8_t buffer[TEMPERATURE_CH_B_RECV_DATA_BUFF_LENGTH];
    uint8_t length;                 // 当前缓冲长度
    uint8_t expected_length;        // 返回有效字节数 - 从地址码开始,到 CRC 结束
    uint8_t last_function_code;     // 当前帧功能码 - 读寄存器 or 写寄存器
    temperature_ch_b_data_t data;   // 封装 PV/SV/... 的数据结构体
} temperature_ch_b_context_t;
#pragma pack()

void temperature_ch_b_init(uint8_t device_index, stream_channel_t dev_channel, uint8_t dev_addr);

void temperature_ch_b_get_state(temperature_ch_b_dev_addr_t devAddr, temperature_ch_b_reg_addr_t regAddr, void* out_buf, uint16_t len);

void temperature_ch_b_operational_cmd(temperature_ch_b_dev_addr_t devAddr, temperature_ch_b_cmd_t cmd, temperature_ch_b_reg_addr_t regAddr, uint16_t regLen);

#endif

