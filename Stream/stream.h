#ifndef __STREAM_H
#define __STREAM_H

#include "stream_util.h"
#include "usart.h"


extern stream_ring_queue_adapter_t usart1_rx_frame_queue_handle;

extern stream_ring_queue_adapter_t usart1_tx_frame_queue_handle;

extern stream_ring_queue_adapter_t usart1_rx_buf_queue_handle;  

extern stream_ring_queue_adapter_t usart1_tx_buf_queue_handle;  


void stream_init(void);

void stream_dev_register(const stream_dev_endpoint_t *endpoint);

void stream_usart1_tx_submit(UART_HandleTypeDef *huart, const uint8_t *pData, uint16_t size);

void stream_usart1_tx_process(UART_HandleTypeDef *huart);

void stream_usart1_rx_process(UART_HandleTypeDef *huart);

#endif


