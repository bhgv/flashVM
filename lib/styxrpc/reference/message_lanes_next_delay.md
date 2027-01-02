# `styxrpc_message_lanes_next_delay`

[Русский](message_lanes_next_delay.ru.md)

```c
#include <styxrpc/message_lanes.h>
int styxrpc_message_lanes_next_delay(const StyxRpcMessageLanes *lanes, uint64_t now_ms);
```

Linux C SDK, `StyxRpc::message_lanes`. After [step](message_lanes_step.md)
returns MORE, the sole owner can obtain the milliseconds until the earliest
future age, retry, probe or outstanding invitation deadline. Values larger
than INT_MAX are clamped. -1 means wait indefinitely for a new application
record, available port credit, incoming data or worker notification.
An already attempted deadline is not a recurring timer. Queue/port progress
must be driven until MORE before waiting. A null or failed controller returns
-1; step reports the error. The function performs no I/O.

The [mounted DisVM owner](../../../disVM/runtime/terminal_launch/paired_lanes.c)
uses an eventfd for these notifications and a finite timeout only for queued
burst gathering or an active controller deadline.

[Regression](../tests/message_lanes_deadline.c) · [Source](../src/message_lanes.c)
