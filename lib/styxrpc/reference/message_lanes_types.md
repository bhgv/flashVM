# `styxrpc_message_lanes_types`

[Русский](message_lanes_types.ru.md)

```c
#include <styxrpc/message_lanes.h>

int styxrpc_message_lanes_types(StyxRpcMessageLanes *lanes,
    StyxRpcMessageType types[STYXRPC_MESSAGE_LANES_TYPES], uint32_t lane_tag, uint32_t tcp_tag);
```

Linux C SDK. Link `StyxRpc::message_lanes`.

Write both registrations for `lanes` into caller-owned `types`. Choose distinct nonzero `lane_tag` and `tcp_tag` values unused by other registrations in this port direction. They identify the lane and TCP control schemas, respectively. Return 1 on success or 0 for invalid arguments. Copy the registrations into the base port specification on each side. The controller must outlive the port callbacks. Use the optional third [parallel registration](message_lanes_parallel.md) to negotiate more slots.

[Lane setup](../MESSAGE_LANES.md) · [Two-process fixture](../tests/message_lanes.c) · [Source](../src/message_lanes.c)
