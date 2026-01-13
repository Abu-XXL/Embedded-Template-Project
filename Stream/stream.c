#include "stream.h"
#include "stream_router.h"


// 接收状态机 
typedef enum {
  STREAM_USART1_RX_STATE_WAIT_ADDR = 0,   // 等待设备终端地址
  STREAM_USART1_RX_STATE_SEND_FRAME,      // 发送数据帧
} stream_rx_state_t;

static stream_frame_queue_t usart1_rx_frame_queue;                // 接收帧描述符队列
static stream_frame_queue_t usart1_tx_frame_queue;                // 发送帧描述符队列
static stream_buf_queue_t usart1_rx_buf_queue;                    // 接收字节流缓冲区
static stream_buf_queue_t usart1_tx_buf_queue;                    // 发送字节流缓冲区

stream_ring_queue_adapter_t usart1_rx_frame_queue_handle;         // 接收帧描述符队列句柄
stream_ring_queue_adapter_t usart1_tx_frame_queue_handle;         // 发送帧描述符队列句柄
stream_ring_queue_adapter_t usart1_rx_buf_queue_handle;           // 接收字节流缓冲区句柄
stream_ring_queue_adapter_t usart1_tx_buf_queue_handle;           // 发送字节流缓冲区句柄

static stream_rx_state_t usart1_rx_state = STREAM_USART1_RX_STATE_WAIT_ADDR;  // 状态机标志
static uint8_t           current_frame_address = 0xFF;                        // 当前帧终端设备地址
static uint16_t          current_frame_offset = 0;                            // 当前帧相对于帧头的偏移量，单位字节
static stream_frame_describe_t current_frame;                                 // 用于存储、弹出当前接收帧描述符


// stream 层初始化
void stream_init(void)
{
    // 创建各环形队列的通用适配器句柄, 将具体队列结构包装为通用 stream_ring_queue_adapter_t
    usart1_rx_frame_queue_handle = stream_frame_queue_adapter(&usart1_rx_frame_queue);
    usart1_tx_frame_queue_handle = stream_frame_queue_adapter(&usart1_tx_frame_queue);
    usart1_rx_buf_queue_handle   = stream_buf_queue_adapter(&usart1_rx_buf_queue);
    usart1_tx_buf_queue_handle   = stream_buf_queue_adapter(&usart1_tx_buf_queue);

    // 初始化各通用环形队列, 将 head/tail 索引复位，使队列为空
    stream_ring_queue_init(&usart1_rx_frame_queue_handle);
    stream_ring_queue_init(&usart1_tx_frame_queue_handle);
    stream_ring_queue_init(&usart1_rx_buf_queue_handle);
    stream_ring_queue_init(&usart1_tx_buf_queue_handle);
}

// 注册通信终端设备
void stream_dev_register(const stream_dev_endpoint_t *endpoint)
{
  stream_dev_dispatcher_register(endpoint);
}

// 提交数据到串口发送缓冲区
void stream_usart1_tx_submit(UART_HandleTypeDef *huart, const uint8_t *pData, uint16_t size)
{
  if(huart->Instance != USART1) {
    return ;
  }

  if(stream_ring_queue_space(&usart1_tx_buf_queue_handle) < size) { // 溢出，丢弃当前帧
    return ;
  }
  
  stream_frame_describe_t frame = {         // 记录数据帧
    .frame_start = *usart1_tx_buf_queue_handle.tail,
    .frame_len = size,
  };

  for (uint16_t i = 0; i < size; i++) {     // 缓存数据帧  
    stream_ring_queue_push(&usart1_tx_buf_queue_handle,&pData[i]);
  }

  stream_ring_queue_push(&usart1_tx_frame_queue_handle,&frame);
}

// 发送缓冲区数据，按帧发送
void stream_usart1_tx_process(UART_HandleTypeDef *huart)
{
  uint8_t byte;

  if (huart->Instance != USART1) 
  {
    return ;
  }

  if(stream_ring_queue_pop(&usart1_tx_buf_queue_handle,&byte) != true)  // 提取一字节数据
  {
    return ;
  }

  HAL_UART_Transmit_IT(&huart1 ,&byte ,sizeof(byte));         // 调用 huart TXE 中断开始发送数据，TC 中断收尾
}

// 分配串口接收缓冲区内的数据，单字节推进
void stream_usart1_rx_process(UART_HandleTypeDef *huart) 
{
  uint8_t byte;

  if (huart->Instance != USART1) {
    return ;
  }

  if (stream_ring_queue_is_empty(&usart1_rx_frame_queue_handle)) {
    return ;  // 没有数据帧直接结束
  } else {    // 获取当前接收帧描述符
    stream_ring_queue_peek(&usart1_rx_frame_queue_handle, &current_frame); 
  }

  if(stream_ring_queue_pop(&usart1_rx_buf_queue_handle, &byte) != true) { // 提取新一帧数据终端设备地址
    return ;
  }

  switch (usart1_rx_state) {
    case STREAM_USART1_RX_STATE_WAIT_ADDR: {  // 赋值终端设备地址
      current_frame_offset++;
      current_frame_address = byte;
      stream_dev_dispatcher_dispatch_byte(STREAM_CHANNEL_USART1, STREAM_PROTOCOL_MODBUS_RTU, current_frame_address, byte);
      usart1_rx_state = STREAM_USART1_RX_STATE_SEND_FRAME;
      break;
    }
    case STREAM_USART1_RX_STATE_SEND_FRAME: { // 适配发送数据帧 
      if (current_frame_offset < current_frame.frame_len) {
        current_frame_offset++;
        stream_dev_dispatcher_dispatch_byte(STREAM_CHANNEL_USART1, STREAM_PROTOCOL_MODBUS_RTU, current_frame_address, byte);
      } else {
        stream_ring_queue_pop(&usart1_rx_frame_queue_handle, &current_frame); // 取出/丢弃当前帧
        current_frame_offset = 0;                                // 重置偏移量
        current_frame_address = 0xFF;                            // 重置设备地址
        usart1_rx_state = STREAM_USART1_RX_STATE_WAIT_ADDR;      // 重置状态机
      }
      break;
    }
    default: {
      stream_ring_queue_pop(&usart1_rx_frame_queue_handle, &current_frame); // 取出/丢弃当前帧
      current_frame_offset = 0;                                  // 重置偏移量
      current_frame_address = 0xFF;                              // 重置设备地址
      current_frame_address = STREAM_USART1_RX_STATE_WAIT_ADDR;  // 重置状态机
      break;
    }
  }
}

