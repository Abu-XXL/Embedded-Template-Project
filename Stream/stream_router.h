#ifndef __STREAM_ROUTER_H
#define __STREAM_ROUTER_H

#include "stream_util.h"

#define STREAM_DEV_ENDPOINT_MAX   255       // 最大终端设备数量


void stream_dev_dispatcher_register(const stream_dev_endpoint_t *endpoint);

void stream_dev_dispatcher_dispatch_byte(stream_channel_t channel, stream_protocol_t protocol, uint8_t address, uint8_t byte);

#endif
