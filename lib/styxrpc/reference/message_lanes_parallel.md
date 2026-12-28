# `styxrpc_message_lanes_parallel`

[Русский](message_lanes_parallel.ru.md)

```c
#include <styxrpc/message_lanes.h>

int styxrpc_message_lanes_parallel(StyxRpcMessageLanes *lanes, uint32_t max_lanes,
    size_t receive_bytes, uint32_t send_tag, StyxRpcMessageType *capability);
```

Linux C SDK. Link `StyxRpc::message_lanes`.

Configure parallel capacity once on an unbound `lanes` controller. `max_lanes`
is a positive upper bound per direction. The SDK reserves at most one slot
per configured application tag. `receive_bytes` is the positive aggregate
budget for staged encoded incoming bytes. Per-batch budgets still apply,
and worker buffers and packet boundary indexes are additional memory.

On success the function returns 1 and writes a registration into
caller-owned `capability`. Set `send_tag` to a nonzero tag distinct from
other registrations on the same port. Add this registration alongside the
two ordinary lane registrations before opening or publishing the port.
The controller must outlive the registrations. Invalid settings,
a second call, or allocation failure return 0 and preserve the original
capacity and output. Setup allocates local state and starts data workers
only after successful offers.

The port sends capacity only after seeing the peer capability in the
binding declaration. Both endpoints must advertise the extension for
multiple lanes. A single-lane peer uses the ordinary profile on the same
base connection. Different advertised limits result in the lower effective
slot count. Workers may signal the application's `notify` concurrently.

[Setup](../MESSAGE_LANES.md) · [Two-process test](../tests/message_lanes.c) · [Source](../src/message_lanes_parallel.c)
