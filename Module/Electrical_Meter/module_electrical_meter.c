#include "module_electrical_meter.h"

static electrical_meter_dds_context_t electrical_meter_dds_sum_dev_contexts[ELECTRICAL_METER_DDS_DEVICE_MAX];

static uint16_t modbus_crc16_calc(const uint8_t *data, uint16_t len);
static bool modbus_crc16_check(const uint8_t *data, uint16_t len, uint16_t crc);
static void electrical_meter_dds_recv_reset(electrical_meter_dds_context_t *ctx);
static void electrical_meter_dds_recv_frame(uint8_t byte, void *context);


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

// Modbus CRC16 校验码检验
static bool  modbus_crc16_check(const uint8_t *data, uint16_t len, uint16_t crc)
{
    uint16_t calc_crc = modbus_crc16_calc(data, len);
    return (calc_crc == crc);
}

// 注册电表总管道采样传感器终端设备
void electrical_meter_dds_init(uint8_t device_index, stream_channel_t dev_channel, uint8_t dev_addr)
{
    if (device_index >= ELECTRICAL_METER_DDS_DEVICE_MAX) {
        return;
    }

    electrical_meter_dds_context_t *ctx = &electrical_meter_dds_sum_dev_contexts[device_index];
    memset(ctx, 0, sizeof(*ctx));
    ctx->state = ELECTRICAL_METER_DDS_RX_STATE_WAIT_ADDRESS;

    stream_dev_endpoint_t ep = {
        .dev_channel  = dev_channel,
        .dev_protocol = STREAM_PROTOCOL_MODBUS_RTU,       // 同类型设备默认协议相同
        .dev_address  = dev_addr,
        .dev_callback = electrical_meter_dds_recv_frame,
        .dev_context  = ctx,
    };

    stream_dev_register(&ep);
}

// 读取电表总管道采样设备 已获取/缓存 的寄存器数据
void electrical_meter_dds_get_data(electrical_meter_dds_dev_no_t devNo, electrical_meter_dds_reg_addr_t regAddr, void* out_buf, uint16_t len)
{
    switch (regAddr)
    {
    case ELECTRICAL_METER_DDS_ADDR_V:
        memcpy(out_buf, &electrical_meter_dds_sum_dev_contexts[devNo].data.v, len);
        break;
    case ELECTRICAL_METER_DDS_ADDR_I:
        memcpy(out_buf, &electrical_meter_dds_sum_dev_contexts[devNo].data.i, len);
        break;
    case ELECTRICAL_METER_DDS_ADDR_P:
        memcpy(out_buf, &electrical_meter_dds_sum_dev_contexts[devNo].data.p, len);
        break;
    default:
        break;
    }
}

//发送读电表传感器指令
void electrical_meter_dds_operational_read_cmd(electrical_meter_dds_dev_addr_t devAddr, electrical_meter_dds_cmd_t cmd, electrical_meter_dds_reg_addr_t regAddr, uint16_t regLen)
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

//发送写电表传感器指令
void electrical_meter_dds_operational_write_cmd(electrical_meter_dds_dev_addr_t devAddr, electrical_meter_dds_cmd_t cmd, electrical_meter_dds_reg_addr_t regAddr, uint16_t regLen, uint8_t numByte, electrical_meter_dds_sw_t sw)
{
    uint8_t frame[11];

    frame[0] = (uint8_t)devAddr;
    frame[1] = (uint8_t)cmd;

    frame[2] = (uint8_t)((regAddr >> 8) & 0xFF);
    frame[3] = (uint8_t)(regAddr & 0xFF);

    frame[4] = (uint8_t)((regLen >> 8) & 0xFF);
    frame[5] = (uint8_t)(regLen & 0xFF);

    frame[6] = (uint8_t)(numByte);

    frame[7] = (uint8_t)((sw >> 8) & 0xFF);
    frame[8] = (uint8_t)(sw & 0xFF);

    uint16_t crc = modbus_crc16_calc(frame, 9);
    frame[9] = (uint8_t)(crc & 0xFF);        // CRC Low
    frame[10] = (uint8_t)((crc >> 8) & 0xFF); // CRC High

    stream_usart3_tx_submit(&huart3, frame, sizeof(frame));
}

// 重置终端设备状态机
static void electrical_meter_dds_recv_reset(electrical_meter_dds_context_t *ctx)
{
    memset(ctx->buffer, 0, sizeof(ctx->buffer));
    ctx->length = 0;
    ctx->expected_length = 0;
    ctx->last_function_code = 0;
    ctx->state = ELECTRICAL_METER_DDS_RX_STATE_WAIT_ADDRESS;
}

// 解析电表传感器数据帧
static void electrical_meter_dds_recv_frame(uint8_t byte, void *context)
{
    electrical_meter_dds_context_t *ctx = (electrical_meter_dds_context_t *)context;

    switch (ctx->state) {
    case ELECTRICAL_METER_DDS_RX_STATE_WAIT_ADDRESS: {      // 地址码
        ctx->buffer[ctx->length++] = byte;
        ctx->state = ELECTRICAL_METER_DDS_RX_STATE_WAIT_FUNCTION;
        
        // MODBUS FRAME TEST START *****
        // printf("RX START %d\n", frame_number_counter);
        // MODBUS FRAME TEST STOP  *****
        
        break;
    }
    case ELECTRICAL_METER_DDS_RX_STATE_WAIT_FUNCTION: {     // 功能码
        ctx->buffer[ctx->length++] = byte;
        ctx->last_function_code = byte;

        if (byte == ELECTRICAL_METER_DDS_CMD_READ_REG)
        {
            ctx->state = ELECTRICAL_METER_DDS_RX_STATE_READ_WAIT_LEN;
        }
        else if (byte == ELECTRICAL_METER_DDS_CMD_WRITE_REG)
        {
            ctx->state = ELECTRICAL_METER_DDS_RX_STATE_WRITE_RECV_REG_H;
        }
        else
        {
            electrical_meter_dds_recv_reset(ctx);
        }
        break;
    }
    case ELECTRICAL_METER_DDS_RX_STATE_READ_WAIT_LEN: {     // 读寄存器应答
        ctx->buffer[ctx->length++] = byte;
        ctx->expected_length = byte + 3 + ELECTRICAL_METER_DDS_CRC_LENGTH;
        ctx->state = ELECTRICAL_METER_DDS_RX_STATE_READ_RECV_DATA;
        break;
    }
    case ELECTRICAL_METER_DDS_RX_STATE_READ_RECV_DATA: {    // 写寄存器应答
        ctx->buffer[ctx->length++] = byte;

        if (ctx->length >= ctx->expected_length - ELECTRICAL_METER_DDS_CRC_LENGTH)
        {
            ctx->state = ELECTRICAL_METER_DDS_RX_STATE_RECV_CRC_LOW;
        }
        break;
    }
    case ELECTRICAL_METER_DDS_RX_STATE_WRITE_RECV_REG_H:
    case ELECTRICAL_METER_DDS_RX_STATE_WRITE_RECV_REG_L:
    case ELECTRICAL_METER_DDS_RX_STATE_WRITE_RECV_NUMBER_H:
    case ELECTRICAL_METER_DDS_RX_STATE_WRITE_RECV_NUMBER_L: {

        ctx->buffer[ctx->length++] = byte;

        if (ctx->state == ELECTRICAL_METER_DDS_RX_STATE_WRITE_RECV_NUMBER_L)
        {
            ctx->state = ELECTRICAL_METER_DDS_RX_STATE_RECV_CRC_LOW;
        }
        else
        {
            ctx->state++;
        }
        break;
    }
    case ELECTRICAL_METER_DDS_RX_STATE_RECV_CRC_LOW: {      // CRC 低八位
        ctx->buffer[ctx->length++] = byte;
        ctx->state = ELECTRICAL_METER_DDS_RX_STATE_RECV_CRC_HIGH;
        break;
    }
    case ELECTRICAL_METER_DDS_RX_STATE_RECV_CRC_HIGH: {     // CRC高八位
        ctx->buffer[ctx->length++] = byte;

        uint16_t recv_crc = ctx->buffer[ctx->length - 2] | (ctx->buffer[ctx->length - 1] << 8);

        if (modbus_crc16_check(ctx->buffer, ctx->length - 2, recv_crc))
        {
            // MODBUS FRAME TEST START *****
            // printf("RX OVER %d\n", frame_number_counter);
            // MODBUS FRAME TEST STOP  *****
            
            if (ctx->last_function_code == ELECTRICAL_METER_DDS_CMD_READ_REG)
            {
                ctx->data.v = (ctx->buffer[3] << 8) | ctx->buffer[4];
                ctx->data.i = (ctx->buffer[9] << 8) | ctx->buffer[10];
                ctx->data.p = (ctx->buffer[19] << 8) | ctx->buffer[20];
            }
            else if (ctx->last_function_code == ELECTRICAL_METER_DDS_CMD_WRITE_REG)
            {
                // ... ... 
            }
        }

        electrical_meter_dds_recv_reset(ctx);
        break;
    }
    default:
        electrical_meter_dds_recv_reset(ctx);
        break;
    }
}

