# FRE API · Status events

[Русский](fre-c-api-status.ru.md) · [Course](fre-c-start.md) · [API](fre-c-api-context.md)

![Each FIFO event goes either to a host copy or to an AVM2 StatusEvent](images/fre-c-api-status.svg)

Link with `flashvm`. One context owns one FIFO. The sender passes a callback token. The receiver uses its host instance. No ActionScript runs on the posting thread as part of enqueueing.

```c
#include "flashvm/fre.h"

FREResult FREDispatchStatusEventAsync(FREContext context,
    const uint8_t *code, const uint8_t *level);
FVM_Result fvm_fre_context_poll_status(FVM_FREContext *context, FVM_FREStatus *out);
FVM_Result fvm_fre_context_dispatch_status(FVM_FREContext *context, FVM_Object *target);
```

## Producer on any thread

**[FREDispatchStatusEventAsync](../../flashVM/doc/FREDISPATCHSTATUSEVENTASYNC.md)** takes the live `FREContext` and two NUL-terminated UTF-8 fields. Each can hold 4096 bytes before the first NUL. Keep the inputs readable through return. `FRE_OK` means both fields have been copied. It does not confirm delivery.

```c
#include "flashvm/fre.h"

FREResult ready(FREContext token)
{
    return FREDispatchStatusEventAsync(token,
        (const uint8_t *)"meter.ready", (const uint8_t *)"info");
}
```

Pass the token to a worker using synchronization. It becomes usable on entry to the context initializer and does not keep the instance alive. A null argument, stale token, invalid UTF-8, excessive length, a context already finalizing or VM detachment gives `FRE_INVALID_ARGUMENT`. A full queue of 64 pending events gives `FRE_INSUFFICIENT_MEMORY` and retains earlier messages. A failed post inserts nothing. Decide whether to retry later or report loss.

## Consumer on the idle owner thread

**[poll_status](../../flashVM/doc/FVM_FRE_CONTEXT_POLL_STATUS.md)** copies the oldest event to writable `out`. Each field in `FVM_FREStatus` has room for 4096 bytes and a terminator. A successful copy survives context disposal. Failure preserves the output. See the [host example](fre-c-notify.md).

**[dispatch_status](../../flashVM/doc/FVM_FRE_CONTEXT_DISPATCH_STATUS.md)** delivers the oldest event synchronously to a rooted AVM2 EventDispatcher from the same VM. Script listeners see a StatusEvent of type `status` with the original code and level. A listener may dispose the context. Recheck ownership before another delivery.

Either consumer returns `FVM_NOT_FOUND` on an empty queue. Invalid target, detached or busy instance gives `FVM_INVALID_ARGUMENT` before removal. A valid dispatch without listeners still returns `FVM_OK`. After removal, event construction or listener failure propagates without putting the event back.

## Check the sequence

Post one `meter.ready`. Poll it and then dispatch to a valid target. Expect `FVM_OK` followed by `FVM_NOT_FOUND`. Repeat with an invalid dispatch target first. The poll should now succeed. Compare the [threaded test](../../flashVM/tests/fre_status.cpp) with the [AVM2 delivery test](../../flashVM/tests/fre_status_avm2.cpp).

[Previous](fre-c-api-values.md) · [Start again](fre-c-start.md)
