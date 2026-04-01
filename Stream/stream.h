#ifndef __STREAM_H
#define __STREAM_H

#include "stream_util.h"
#include "usart.h"
#include "gpio.h"


#pragma pack(1)
typedef struct {                              // 串口发送引擎、缓冲管理
  UART_HandleTypeDef *huart;                  // 串口号
  bool is_rs485;                              // 是否启用 RS485
  volatile stream_rs485_bus_state_t bus_state;// RS485 总线状态
  stream_ring_queue_adapter_t *tx_buf_q;      // 发送缓冲区
  stream_ring_queue_adapter_t *frame_q;       // 发送帧描述表
  stream_frame_describe_t current_frame;      // 当前帧
  volatile uint16_t sent_count;               // 当前帧已发送字节数
  volatile uint32_t tx_done_tick;             // TC 到达时间
  uint32_t tx2rx_delay_ms;                    // 发送完成到切 RX 的延时
  volatile uint32_t wait_resp_tick;           // 应答开始时间
  uint32_t resp_timeout_ms;                   // 应答超时时间
  volatile uint32_t last_frame_tx_done_tick;  // 上一帧发送完成时间
  uint32_t frame_tx_interval_ms;              // 帧发送间隔时间
} stream_usart_bus_ctrl_t;
#pragma pack()

// MODBUS FRAME TEST START *****
// extern volatile uint32_t frame_number_counter;
// MODBUS FRAME TEST STOP  *****

extern stream_ring_queue_adapter_t usart3_rx_frame_queue_handle;

extern stream_ring_queue_adapter_t usart3_tx_frame_queue_handle;

extern stream_ring_queue_adapter_t usart3_rx_buf_queue_handle;  

extern stream_ring_queue_adapter_t usart3_tx_buf_queue_handle;  

extern stream_usart_bus_ctrl_t usart3_bus;

void stream_init(UART_HandleTypeDef *huart);

void stream_dev_register(const stream_dev_endpoint_t *endpoint);

void stream_usart3_tx_submit(UART_HandleTypeDef *huart, const uint8_t *pData, uint16_t size);

void stream_usart3_tx_process(UART_HandleTypeDef *huart);

void stream_usart3_rx_process(UART_HandleTypeDef *huart);

#endif


