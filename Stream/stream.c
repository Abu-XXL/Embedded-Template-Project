#include "stream.h"
#include "stream_router.h"

// MODBUS FRAME TEST START *****
// volatile uint32_t frame_number_counter = 0;
// MODBUS FRAME TEST STOP  *****

// 接收帧状态机 
typedef enum {
  STREAM_USART3_RX_STATE_WAIT_ADDR = 0,   // 等待设备终端地址
  STREAM_USART3_RX_STATE_SEND_FRAME,      // 发送数据帧
} stream_rx_state_t;

static stream_frame_queue_t usart3_rx_frame_queue;                // 接收帧描述符队列
static stream_frame_queue_t usart3_tx_frame_queue;                // 发送帧描述符队列
static stream_buf_queue_t usart3_rx_buf_queue;                    // 接收字节流缓冲区
static stream_buf_queue_t usart3_tx_buf_queue;                    // 发送字节流缓冲区

stream_ring_queue_adapter_t usart3_rx_frame_queue_handle;         // 接收帧描述符队列句柄
stream_ring_queue_adapter_t usart3_tx_frame_queue_handle;         // 发送帧描述符队列句柄
stream_ring_queue_adapter_t usart3_rx_buf_queue_handle;           // 接收字节流缓冲区句柄
stream_ring_queue_adapter_t usart3_tx_buf_queue_handle;           // 发送字节流缓冲区句柄

stream_usart_bus_ctrl_t usart3_bus;                                           // 串口3总线管理
static stream_rx_state_t usart3_rx_state = STREAM_USART3_RX_STATE_WAIT_ADDR;  // 接收帧处理状态机标志
static uint8_t           current_frame_address = 0xFF;                        // 当前帧终端设备地址
static uint16_t          current_frame_offset = 0;                            // 当前帧相对于帧头的偏移量，单位字节
static stream_frame_describe_t current_frame;                                 // 用于存储、弹出当前接收帧描述符


// 通信总线初始化
static void stream_usart_bus_init (
  stream_usart_bus_ctrl_t       *bus, 
  UART_HandleTypeDef            *huart, 
  bool                          is_rs485, 
  stream_ring_queue_adapter_t   *tx_buf, 
  stream_ring_queue_adapter_t   *frame_q,
  uint32_t                      tx2rx_delay_ms, 
  uint32_t                      timeout_ms,
  uint32_t                      frame_tx_interval_ms
) 
{
    bus->huart = huart;
    bus->is_rs485 = is_rs485;
    bus->tx_buf_q = tx_buf;
    bus->frame_q  = frame_q;
    bus->bus_state = STREAM_RS485_BUS_STATE_IDLE;
    bus->tx2rx_delay_ms = tx2rx_delay_ms;
    bus->resp_timeout_ms = timeout_ms;
    bus->frame_tx_interval_ms = frame_tx_interval_ms;
}

// stream 层初始化
void stream_init(UART_HandleTypeDef *huart)
{
    // 创建各环形队列的通用适配器句柄, 将具体队列结构包装为通用 stream_ring_queue_adapter_t
    usart3_rx_frame_queue_handle = stream_frame_queue_adapter(&usart3_rx_frame_queue);
    usart3_tx_frame_queue_handle = stream_frame_queue_adapter(&usart3_tx_frame_queue);
    usart3_rx_buf_queue_handle   = stream_buf_queue_adapter(&usart3_rx_buf_queue);
    usart3_tx_buf_queue_handle   = stream_buf_queue_adapter(&usart3_tx_buf_queue);

    // 初始化各通用环形队列, 将 head/tail 索引复位，使队列为空
    stream_ring_queue_init(&usart3_rx_frame_queue_handle);
    stream_ring_queue_init(&usart3_tx_frame_queue_handle);
    stream_ring_queue_init(&usart3_rx_buf_queue_handle);
    stream_ring_queue_init(&usart3_tx_buf_queue_handle);

    // 初始化通信总线
    stream_usart_bus_init (
      &usart3_bus, 
      huart, 
      true, 
      &usart3_tx_buf_queue_handle, 
      &usart3_tx_frame_queue_handle, 
      3,            // TX 完成到切 RX 的延时，单位毫秒
      300,              // 应答超时时间，单位毫秒
      10      // 帧发送间隔时间，单位毫秒
    );
}

// 注册通信终端设备
void stream_dev_register(const stream_dev_endpoint_t *endpoint)
{
  stream_dev_dispatcher_register(endpoint);
}

// 提交数据到串口发送缓冲区
void stream_usart3_tx_submit(UART_HandleTypeDef *huart, const uint8_t *pData, uint16_t size)
{
  if(huart->Instance != USART3) {
    return ;
  }

  if(stream_ring_queue_space(usart3_bus.tx_buf_q) < size) { // 溢出，丢弃当前帧
    return ;
  }
  
  stream_frame_describe_t frame = {         // 记录数据帧
    .frame_start = *(usart3_bus.tx_buf_q->tail),
    .frame_len = size,
  };

  for (uint16_t i = 0; i < size; i++) {     // 缓存数据帧  
    stream_ring_queue_push(usart3_bus.tx_buf_q,&pData[i]);
  }

  stream_ring_queue_push(usart3_bus.frame_q,&frame);

  // TEST START *****
  // printf("TO TX BUF: ");
  // for(int j = 0; j < size ; j++) {
  //   printf("%04X ", pData[j]);
  // }
  // printf("\n");
  // TEST STOP  *****

}

// 发送缓冲区数据，按帧发送
void stream_usart3_tx_process(UART_HandleTypeDef *huart)
{
  // TEST START *****
  // static uint8_t test[255];
  // TEST STOP  *****

  if (huart->Instance != USART3) {
    return ;
  }

  if (usart3_bus.bus_state == STREAM_RS485_BUS_STATE_IDLE && !stream_ring_queue_is_empty(usart3_bus.frame_q)) { // 空闲 → 启动发送

    // 发送间隔检测，确保帧间至少有一定时间间隔，避免总线过载
    uint32_t interval_ms = HAL_GetTick() - usart3_bus.last_frame_tx_done_tick;
    if (interval_ms < usart3_bus.frame_tx_interval_ms) {
      return ;
    }

    stream_ring_queue_pop(usart3_bus.frame_q, &usart3_bus.current_frame);
    usart3_bus.sent_count = 0;

    // TEST START *****
    // if (stream_ring_queue_peek_n(usart3_bus.tx_buf_q, test, usart3_bus.current_frame.frame_len)) {
    //     // temp_buf[0] 对应 head
    //     // temp_buf[9] 对应 head + 9
    // }
    // TEST STOP  *****

    if (usart3_bus.is_rs485) {
      RS485_DE_TX();
    }
    usart3_bus.bus_state = STREAM_RS485_BUS_STATE_TX;
    // TEST START *****
      // printf("TO TX BUS: ");
      // for(int j = 0; j<usart3_bus.current_frame.frame_len;j++){
      //   printf("%04X ",test[j]);
      // }
      // printf("\n");
    // TEST STOP  *****
    __HAL_UART_ENABLE_IT(usart3_bus.huart, UART_IT_TXE);  // 启动 TXE 中断
  }

  if (usart3_bus.bus_state == STREAM_RS485_BUS_STATE_TX_DONE_WAIT) {
    uint32_t tx2rx_ms = HAL_GetTick() - usart3_bus.tx_done_tick;
    if (tx2rx_ms >= usart3_bus.tx2rx_delay_ms) {
      // TEST START *****
      // printf("WAIT TX TO RX T: %d\n",tx2rx_ms);
      // TEST STOP  *****

      // MODBUS FRAME TEST START *****
      // frame_number_counter++;
      // printf("TX %d\n", frame_number_counter);
      // MODBUS FRAME TEST STOP  *****
      
      RS485_DE_RX();

      if (usart3_bus.is_rs485) {
        usart3_bus.bus_state = STREAM_RS485_BUS_STATE_WAIT_REPLY;
        usart3_bus.wait_resp_tick = HAL_GetTick();
      } else {
        usart3_bus.bus_state = STREAM_RS485_BUS_STATE_IDLE;
      }
    }
  }

  if (usart3_bus.bus_state == STREAM_RS485_BUS_STATE_WAIT_REPLY) {  // 等待应答 → 超时检测
    uint32_t resp_ms = HAL_GetTick() - usart3_bus.wait_resp_tick;
    if (resp_ms >= usart3_bus.resp_timeout_ms) {
      // 应答超时
      // TEST START *****
      // printf("OVER TIME CMD: ");
      // for(int j = 0; j<usart3_bus.current_frame.frame_len;j++){
      //   printf("%04X ",test[j]);
      // }
      // printf(" T: %d\n",resp_ms);
      // TEST STOP  *****
      usart3_bus.bus_state = STREAM_RS485_BUS_STATE_IDLE;
      usart3_bus.last_frame_tx_done_tick = HAL_GetTick();
    }
  }
}

// 分配串口接收缓冲区内的数据，单字节推进
void stream_usart3_rx_process(UART_HandleTypeDef *huart) 
{
  uint8_t byte;

  if (huart->Instance != USART3) {
    return ;
  }

  if (stream_ring_queue_is_empty(&usart3_rx_frame_queue_handle)) {
    return ;  // 没有数据帧直接结束
  } else {    // 获取当前接收帧描述符
    stream_ring_queue_peek(&usart3_rx_frame_queue_handle, &current_frame); 
  }

  if(stream_ring_queue_pop(&usart3_rx_buf_queue_handle, &byte) != true) { // 提取新一帧数据终端设备地址
    return ;
  }

  switch (usart3_rx_state) {
    case STREAM_USART3_RX_STATE_WAIT_ADDR: {  // 赋值终端设备地址
      current_frame_offset++;
      current_frame_address = byte;
      stream_dev_dispatcher_dispatch_byte(STREAM_CHANNEL_USART3, STREAM_PROTOCOL_MODBUS_RTU, current_frame_address, byte);
      usart3_rx_state = STREAM_USART3_RX_STATE_SEND_FRAME;
      break;
    }
    case STREAM_USART3_RX_STATE_SEND_FRAME: { // 适配发送数据帧 
      stream_dev_dispatcher_dispatch_byte(STREAM_CHANNEL_USART3, STREAM_PROTOCOL_MODBUS_RTU, current_frame_address, byte);
      current_frame_offset++;
      
      if (current_frame_offset >= current_frame.frame_len) {
        stream_ring_queue_pop(&usart3_rx_frame_queue_handle, &current_frame); // 取出/丢弃当前帧
        current_frame_offset = 0;                                // 重置偏移量
        current_frame_address = 0xFF;                            // 重置设备地址
        usart3_rx_state = STREAM_USART3_RX_STATE_WAIT_ADDR;      // 重置状态机
      }
      break;
    }
    default: {
      stream_ring_queue_pop(&usart3_rx_frame_queue_handle, &current_frame); // 取出/丢弃当前帧
      current_frame_offset = 0;                                  // 重置偏移量
      current_frame_address = 0xFF;                              // 重置设备地址
      current_frame_address = STREAM_USART3_RX_STATE_WAIT_ADDR;  // 重置状态机
      break;
    }
  }
}

