# `styxrpc_message_lanes_step`

[Русский](message_lanes_step.ru.md)

```c
#include <styxrpc/message_lanes.h>

StyxRpcStatus styxrpc_message_lanes_step(StyxRpcMessageLanes *lanes,
    StyxRpcMessagePort *port, uint64_t now_ms);
```

Linux C SDK. Link `StyxRpc::message_lanes`.

Advance `lanes` on the owner thread of the borrowed `port`, outside its callbacks. Use the same port for the lifetime of the controller and the same monotonic millisecond clock as `send`. The call schedules control records, data work and base sends. Keep running the normal port loop to move the queued base records. Call again on data notifications, port readiness and timer events for the age threshold, probe or invitation deadline. After MORE use [next_delay](message_lanes_next_delay.md) to arm a timer only for an outstanding deadline.

`OK` means the owner progressed. `MORE` means it is waiting for input, a timer, a worker, or available port space. `INVALID` means invalid arguments or a terminal coordinator error. TCP connection and payload I/O run on native workers. A single side-lane failure switches to base delivery.

[Lane setup](../MESSAGE_LANES.md) · [Two-process fixture](../tests/message_lanes.c) · [Source](../src/message_lanes.c)
