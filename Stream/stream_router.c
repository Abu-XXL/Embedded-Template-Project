#include "stream_router.h"

static stream_dev_endpoint_t dev_endpoints[STREAM_DEV_ENDPOINT_MAX];
static uint8_t dev_endpoint_count = 0;

// 终端设备注册
void stream_dev_dispatcher_register(const stream_dev_endpoint_t *endpoint)
{
    if (dev_endpoint_count >= STREAM_DEV_ENDPOINT_MAX) 
    {
        return;
    }
    dev_endpoints[dev_endpoint_count++] = *endpoint;
}

// 查找适配终端设备，发送字节数据
void stream_dev_dispatcher_dispatch_byte(stream_channel_t channel, stream_protocol_t protocol, uint8_t address, uint8_t byte)
{
    for (uint8_t i = 0; i < dev_endpoint_count; i++) 
    {
        const stream_dev_endpoint_t *ep = &dev_endpoints[i];

        if (ep->dev_channel  != channel)  continue;
        if (ep->dev_protocol != protocol) continue;
        if (ep->dev_address  != address)  continue;

        ep->dev_callback(byte, ep->dev_context);
        return;
    }
}
