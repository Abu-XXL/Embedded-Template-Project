#include "module_temperature.h"

static temperature_ch_b_context_t temperature_ch_b_dev_contexts[TEMPERATURE_CH_B_DEVICE_MAX];

static uint16_t modbus_crc16_calc(const uint8_t *data, uint16_t len);
static bool modbus_crc16_check(const uint8_t *data, uint16_t len, uint16_t crc);
static void temperature_ch_b_recv_reset(temperature_ch_b_context_t *ctx);
static void temperature_ch_b_recv_frame(uint8_t byte, void *context);


// Modbus CRC16 校验码计算
static uint16_t modbus_crc16_calc(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;

    for (uint16_t i = 0; i < len; i++)
    {
        crc ^= data[i];

        for (uint8_t j = 0; j < 8; j++)
        {
            if (crc & 0x0001)
            {
                crc >>= 1;
                crc ^= 0xA001;
            }
            else
            {
                crc >>= 1;
            }
        }
    }

    return crc;
}

// // Modbus CRC16 校验码检验
static bool modbus_crc16_check(const uint8_t *data, uint16_t len, uint16_t crc)
{
    uint16_t calc_crc = modbus_crc16_calc(data, len);
    return (calc_crc == crc);
}

// 注册温湿度传感器终端设备
void temperature_ch_b_init(uint8_t device_index, stream_channel_t dev_channel, uint8_t dev_addr)
{
    if (device_index >= TEMPERATURE_CH_B_DEVICE_MAX) {
        return;
    }

    temperature_ch_b_context_t *ctx = &temperature_ch_b_dev_contexts[device_index];
    memset(ctx, 0, sizeof(*ctx));
    ctx->state = TEMPERATURE_CH_B_RX_STATE_WAIT_ADDRESS;

    stream_dev_endpoint_t ep = {
        .dev_channel  = dev_channel,
        .dev_protocol = STREAM_PROTOCOL_MODBUS_RTU,       // 同类型设备默认协议相同
        .dev_address  = dev_addr,
        .dev_callback = temperature_ch_b_recv_frame,
        .dev_context  = ctx,
    };

    stream_dev_register(&ep);
}

// 读取设备 已获取/缓存 的寄存器数据
void temperature_ch_b_get_data(temperature_ch_b_dev_no_t devNo, temperature_ch_b_reg_addr_t regAddr, void* out_buf, uint16_t len)
{
    switch (regAddr)
    {
    case TEMPERATURE_CH_B_ADDR_PV:
        memcpy(out_buf, &temperature_ch_b_dev_contexts[devNo].data.pv, len);
        break;
    case TEMPERATURE_CH_B_ADDR_SV:
        memcpy(out_buf, &temperature_ch_b_dev_contexts[devNo].data.sv, len);
        break;
    default:
        break;
    }
}

// 发送温湿度传感器指令
// void temperature_ch_b_operational_cmd(temperature_ch_b_dev_addr_t devAddr, temperature_ch_b_cmd_t cmd, temperature_ch_b_reg_addr_t regAddr, uint16_t regLen)
// {
//     // 打包数据帧
//     temperature_ch_b_tx_frame_t txFrame;
//     txFrame.devAddr = devAddr;
//     txFrame.cmd = cmd;
//     txFrame.regAddr = regAddr;
//     txFrame.regLen = regLen;
//     uint16_t crc16 = modbus_crc16_calc((uint8_t *)&txFrame, sizeof(temperature_ch_b_tx_frame_t) - TEMPERATURE_CH_B_CRC_LENGTH);
//     txFrame.crc_low = (uint8_t)(crc16 & 0xFF);
//     txFrame.crc_high = (uint8_t)((crc16 >> 8) & 0xFF);

//     // 发送数据帧
//     stream_usart3_tx_submit(&huart3 ,(uint8_t *)&txFrame ,sizeof(temperature_ch_b_tx_frame_t));
// }

void temperature_ch_b_operational_cmd(temperature_ch_b_dev_addr_t devAddr, temperature_ch_b_cmd_t cmd, temperature_ch_b_reg_addr_t regAddr, uint16_t regLen)
{
    uint8_t frame[8];

    frame[0] = (uint8_t)devAddr;
    frame[1] = (uint8_t)cmd;

    frame[2] = (uint8_t)((regAddr >> 8) & 0xFF);
    frame[3] = (uint8_t)(regAddr & 0xFF);

    frame[4] = (uint8_t)((regLen >> 8) & 0xFF);
    frame[5] = (uint8_t)(regLen & 0xFF);

    uint16_t crc = modbus_crc16_calc(frame, 6);
    frame[6] = (uint8_t)(crc & 0xFF);        // CRC Low
    frame[7] = (uint8_t)((crc >> 8) & 0xFF); // CRC High

    stream_usart3_tx_submit(&huart3, frame, sizeof(frame));
}


// 重置终端设备状态机
static void temperature_ch_b_recv_reset(temperature_ch_b_context_t *ctx)
{
    memset(ctx->buffer, 0, sizeof(ctx->buffer));
    ctx->length = 0;
    ctx->expected_length = 0;
    ctx->last_function_code = 0;
    ctx->state = TEMPERATURE_CH_B_RX_STATE_WAIT_ADDRESS;
}

// 解析温湿度传感器数据帧
static void temperature_ch_b_recv_frame(uint8_t byte, void *context)
{
    temperature_ch_b_context_t *ctx = (temperature_ch_b_context_t *)context;

    switch (ctx->state) {
    case TEMPERATURE_CH_B_RX_STATE_WAIT_ADDRESS: {      // 地址码
        ctx->buffer[ctx->length++] = byte;
        ctx->state = TEMPERATURE_CH_B_RX_STATE_WAIT_FUNCTION;
        
        // MODBUS FRAME TEST START *****
        // printf("RX START %d\n", frame_number_counter);
        // MODBUS FRAME TEST STOP  *****
        
        break;
    }
    case TEMPERATURE_CH_B_RX_STATE_WAIT_FUNCTION: {     // 功能码
        ctx->buffer[ctx->length++] = byte;
        ctx->last_function_code = byte;

        if (byte == TEMPEATURE_CH_B_CMD_READ_REG)
        {
            ctx->state = TEMPERATURE_CH_B_RX_STATE_READ_WAIT_LEN;
        }
        else if (byte == TEMPEATURE_CH_B_CMD_WRITE_REG)
        {
            ctx->state = TEMPERATURE_CH_B_RX_STATE_WRITE_RECV_REG_H;
        }
        else
        {
            temperature_ch_b_recv_reset(ctx);
        }
        break;
    }
    case TEMPERATURE_CH_B_RX_STATE_READ_WAIT_LEN: {     // 读寄存器应答
        ctx->buffer[ctx->length++] = byte;
        ctx->expected_length = byte + 3 + TEMPERATURE_CH_B_CRC_LENGTH;
        ctx->state = TEMPERATURE_CH_B_RX_STATE_READ_RECV_DATA;
        break;
    }
    case TEMPERATURE_CH_B_RX_STATE_READ_RECV_DATA: {    // 写寄存器应答
        ctx->buffer[ctx->length++] = byte;

        if (ctx->length >= ctx->expected_length - TEMPERATURE_CH_B_CRC_LENGTH)
        {
            ctx->state = TEMPERATURE_CH_B_RX_STATE_RECV_CRC_LOW;
        }
        break;
    }
    case TEMPERATURE_CH_B_RX_STATE_WRITE_RECV_REG_H:
    case TEMPERATURE_CH_B_RX_STATE_WRITE_RECV_REG_L:
    case TEMPERATURE_CH_B_RX_STATE_WRITE_RECV_DATA_H:
    case TEMPERATURE_CH_B_RX_STATE_WRITE_RECV_DATA_L: {

        ctx->buffer[ctx->length++] = byte;

        if (ctx->state == TEMPERATURE_CH_B_RX_STATE_WRITE_RECV_DATA_L)
        {
            ctx->state = TEMPERATURE_CH_B_RX_STATE_RECV_CRC_LOW;
        }
        else
        {
            ctx->state++;
        }
        break;
    }
    case TEMPERATURE_CH_B_RX_STATE_RECV_CRC_LOW: {      // CRC 低八位
        ctx->buffer[ctx->length++] = byte;
        ctx->state = TEMPERATURE_CH_B_RX_STATE_RECV_CRC_HIGH;
        break;
    }
    case TEMPERATURE_CH_B_RX_STATE_RECV_CRC_HIGH: {     // CRC高八位
        ctx->buffer[ctx->length++] = byte;

        uint16_t recv_crc = ctx->buffer[ctx->length - 2] | (ctx->buffer[ctx->length - 1] << 8);

        if (modbus_crc16_check(ctx->buffer, ctx->length - 2, recv_crc))
        {
            // MODBUS FRAME TEST START *****
            // printf("RX OVER %d\n", frame_number_counter);
            // MODBUS FRAME TEST STOP  *****
            
            if (ctx->last_function_code == TEMPEATURE_CH_B_CMD_READ_REG)
            {
                ctx->data.pv = (ctx->buffer[3] << 8) | ctx->buffer[4];
                ctx->data.sv = (ctx->buffer[7] << 8) | ctx->buffer[8];
            }
            else if (ctx->last_function_code == TEMPEATURE_CH_B_CMD_WRITE_REG)
            {
                uint16_t reg = (ctx->buffer[2] << 8) | ctx->buffer[3];

                uint16_t value = (ctx->buffer[4] << 8) | ctx->buffer[5];

                if (reg == TEMPERATURE_CH_B_ADDR_SV)
                {
                    ctx->data.sv = value;
                }
            }
        }

        temperature_ch_b_recv_reset(ctx);
        break;
    }
    default:
        temperature_ch_b_recv_reset(ctx);
        break;
    }
}

