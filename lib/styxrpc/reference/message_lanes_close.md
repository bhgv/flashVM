# `styxrpc_message_lanes_close`

[Русский](message_lanes_close.ru.md)

```c
#include <styxrpc/message_lanes.h>

void styxrpc_message_lanes_close(StyxRpcMessageLanes *lanes);
```

Linux C SDK. Link `StyxRpc::message_lanes`.

Consume the owned `lanes`, after closing the base port or retiring all its registrations. `NULL` is harmless. Stop using the controller and its callbacks before close. The call cancels outstanding TCP I/O, joins data workers, discards pending records and clears its copy of the session key. Call outside the data workers and keep the notification context alive until return.

[Lane setup](../MESSAGE_LANES.md) · [Two-process fixture](../tests/message_lanes.c) · [Source](../src/message_lanes.c)
