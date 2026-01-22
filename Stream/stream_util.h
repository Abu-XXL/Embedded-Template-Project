#ifndef __STREAM_UTIL_H
#define __STREAM_UTIL_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>


#define STREAM_BUFF_SIZE        4096        // 缓冲区最大字节数
#define STREAM_FRAME_QUEUE_SIZE 255         // 缓冲区数据最大帧数


typedef enum {                              // 通信通道
  STREAM_CHANNEL_USART1 = 0,                // 串口一
  STREAM_CHANNEL_USART2,                    // 串口二
  STREAM_CHANNEL_USART3,                    // 串口三
  STREAM_CHANNEL_UART4,                     // 串口四
  STREAM_CHANNEL_UART5,                     // 串口五
  STREAM_CHANNEL_MAX                        // 最大通信通道数量
} stream_channel_t;             

typedef enum {                              // 协议类型 
  STREAM_PROTOCOL_MODBUS_RTU = 1,           // Modbus RTU 协议
  STREAM_PROTOCOL_PRIVATE_V1,               // 私有协议
} stream_protocol_t;            

typedef enum {                              // RS485 总线状态
  STREAM_RS485_BUS_STATE_IDLE = 0,          // 总线空闲，可发送
  STREAM_RS485_BUS_STATE_TX,                // 正在发送
  STREAM_RS485_BUS_STATE_TX_DONE_WAIT,      // 发送完成切换接收的等待时间
  STREAM_RS485_BUS_STATE_WAIT_REPLY,        // 已发送，等待应答
  STREAM_RS485_BUS_STATE_RX,                // 正在接收
} stream_rs485_bus_state_t;

typedef void (*stream_dev_rx_handler_t)(uint8_t byte, void *dev_context);

#pragma pack(1)
typedef struct {                            // 终端设备注册信息
    stream_channel_t         dev_channel;   // 终端设备通信总线
    stream_protocol_t        dev_protocol;  // 终端设备通信协议
    uint8_t                  dev_address;   // 终端设备通信/逻辑地址
    stream_dev_rx_handler_t  dev_callback;  // 终端设备字节处理回调函数
    void *                   dev_context;   // 终端设备私有数据
} stream_dev_endpoint_t;

typedef struct {                            // 通用环形队列
  void    *buf;                             // 数据缓冲区起始地址
  size_t   elem_size;                       // 每个元素大小（字节）
  size_t   capacity;                        // 队列最大可容纳元素数量
  volatile size_t  *head;                            // 指向外部队列 head 索引
  volatile size_t  *tail;                            // 指向外部队列 tail 索引
} stream_ring_queue_adapter_t;

typedef struct {                            // 字节流缓冲区队列
  uint8_t buf[STREAM_BUFF_SIZE];            // 缓冲区 
  size_t  head;                             // 写操作 
  size_t  tail;                             // 读操作 
} stream_buf_queue_t;

typedef struct {                            // 标记接收帧
  uint16_t frame_start;                     // 数据帧起始位置
  uint16_t frame_len;                       // 数据帧长度
} stream_frame_describe_t;

typedef struct {                            // 接收帧描述符队列
  stream_frame_describe_t frames[STREAM_FRAME_QUEUE_SIZE];
  size_t head;                              // 指向最早未处理的帧
  size_t tail;                              // 指向最新加入的帧
} stream_frame_queue_t;
#pragma pack()


static inline stream_ring_queue_adapter_t stream_frame_queue_adapter(stream_frame_queue_t *q) {  // 创建接收帧描述符队列
  return (stream_ring_queue_adapter_t) {
    .buf = q->frames,
    .elem_size = sizeof(q->frames[0]),
    .capacity = STREAM_FRAME_QUEUE_SIZE,
    .head = &q->head,
    .tail = &q->tail
  };
}

static inline stream_ring_queue_adapter_t stream_buf_queue_adapter(stream_buf_queue_t *q) { // 创建字节流队列
  return (stream_ring_queue_adapter_t) {
    .buf = q->buf,
    .elem_size = sizeof(q->buf[0]),
    .capacity = STREAM_BUFF_SIZE,
    .head = &q->head,
    .tail = &q->tail
  };
}

static inline void stream_ring_queue_init(stream_ring_queue_adapter_t *q) { // 初始化队列  
  *(q->head) = 0;
  *(q->tail) = 0;
}

static inline bool stream_ring_queue_is_empty(const stream_ring_queue_adapter_t *q) { // 返回 true 如果队列为空，否则 false 
  return *(q->head) == *(q->tail);
}

static inline bool stream_ring_queue_is_full(const stream_ring_queue_adapter_t *q) { // 返回 true 如果队列已满，否则 false
  return ((*(q->tail) + 1) % q->capacity) == *(q->head);
}

static inline bool stream_ring_queue_push(stream_ring_queue_adapter_t *q, const void *elem) { // 将 elem 入队，返回 true 成功，返回 false 队列已满
  if (stream_ring_queue_is_full(q)) {
    return false;
  }
  void *dst = (char*)q->buf + (*(q->tail) * q->elem_size);
  memcpy(dst, elem, q->elem_size);
  *(q->tail) = (*(q->tail) + 1) % q->capacity;
  return true;
}

static inline bool stream_ring_queue_pop(stream_ring_queue_adapter_t *q, void *elem) { // 从队列头取出元素到 elem 并推进 head，返回 true 成功，返回 false 队列为空
  if (stream_ring_queue_is_empty(q)) {
    return false;
  }
  void *src = (char*)q->buf + (*(q->head) * q->elem_size);
  memcpy(elem, src, q->elem_size);
  *(q->head) = (*(q->head) + 1) % q->capacity;
  return true;
}

static inline bool stream_ring_queue_peek(const stream_ring_queue_adapter_t *q, void *elem) { // 读取队列头元素到 elem，不修改 head，返回 true 成功，返回 false 队列为空
  if (stream_ring_queue_is_empty(q)) {
    return false;
  }
  void *src = (char*)q->buf + (*(q->head) * q->elem_size);
  memcpy(elem, src, q->elem_size);
  return true;
}

static inline uint16_t stream_ring_queue_space(const stream_ring_queue_adapter_t *q) {
  int16_t space = *(q->head) - *(q->tail) - 1;
  if (space < 0) {
    space += q->capacity;
  }
  return (uint16_t)space;
}


static inline size_t stream_ring_queue_count(const stream_ring_queue_adapter_t *q) {
    size_t head = *(q->head);
    size_t tail = *(q->tail);

    if (tail >= head)
        return tail - head;
    else
        return q->capacity - head + tail;
}


static inline bool stream_ring_queue_peek_n(const stream_ring_queue_adapter_t *q, void *out, size_t len){
    size_t count = stream_ring_queue_count(q);
    if (count < len) {
        return false;   // 数据不够
    }

    size_t head = *(q->head);
    size_t cap  = q->capacity;
    size_t es   = q->elem_size;

    char *dst = (char *)out;
    char *buf = (char *)q->buf;

    /* head 到 buffer 末尾最多能读多少个元素 */
    size_t first_part = cap - head;

    if (len <= first_part) {
        /* 不发生环绕 */
        memcpy(dst,
               buf + head * es,
               len * es);
    } else {
        /* 发生环绕：分两段拷贝 */
        memcpy(dst,
               buf + head * es,
               first_part * es);

        memcpy(dst + first_part * es,
               buf,
               (len - first_part) * es);
    }

    return true;
}



#endif

