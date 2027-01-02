# fvm_fre_context_dispatch_status

[fvm_fre_context_object](FVM_FRE_CONTEXT_OBJECT.md) · [fvm_fre_context_dispatcher](FVM_FRE_CONTEXT_DISPATCHER.md)

[Русский](FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Posting](FREDISPATCHSTATUSEVENTASYNC.md) · [Polling](FVM_FRE_CONTEXT_POLL_STATUS.md)

Deliver one pending native notification as an AVM2 StatusEvent. Link with
`flashvm`. The host explicitly selects the recipient and when to enter
ActionScript. Automatic binding to an AIR ExtensionContext is still open.

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_context_dispatch_status(FVM_FREContext *context,
    FVM_Object *target);
```

Pass a live host [context](FVM_FRE_CONTEXT_CREATE.md) and a rooted AVM2
EventDispatcher in `target` from the same VM. Keep the target alive through
the call. Call on the owner thread outside FRE callbacks. This operation
shares the FIFO with [poll](FVM_FRE_CONTEXT_POLL_STATUS.md). Each event can
be consumed once. There is no waiting for a producer or cancellation.
Listener execution is synchronous and may run application code.

An invalid argument, busy or detached context, or incompatible recipient
gives [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) before dequeue. An empty queue gives [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).
On success the function returns [FVM_OK](../include/flashvm/flashvm.h#L44), even without listeners. Delivery uses
the type `status`, with the UTF-8 code and level posted by the producer.
After removal, construction or dispatch errors propagate without retry.
Check the returned status before scheduling another call. Listeners can
change application state, including disposing the context.

## Example

After a worker has [posted job.done](FREDISPATCHSTATUSEVENTASYNC.md), call
this helper on a host update. Register a listener for StatusEvent.STATUS on
the target beforehand. The listener receives code job.done and level info.

```c
FVM_Result pump_once(FVM_FREContext *instance, FVM_Object *dispatcher)
{
    return fvm_fre_context_dispatch_status(instance, dispatcher);
}
```

One call per update bounds the number of notifications processed in that
update. If the queue is empty, resume the host loop. Do not first call poll
to check for availability, because it consumes the notification.

[Declaration](../include/flashvm/fre.h) · [Host](../src/capi/fre_dispatch.cpp) · [AVM2](../src/avm2/fre_status.cpp) · [Example and test](../tests/fre_status_avm2.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fre_context_dispatch_status` | function | [include/flashvm/fre.h:219](../include/flashvm/fre.h#L219) |
| `fvm_fre_context_dispatcher` | function | [include/flashvm/fre.h:228](../include/flashvm/fre.h#L228) |
| `fvm_fre_context_object` | function | [include/flashvm/fre.h:237](../include/flashvm/fre.h#L237) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:61](../src/capi/fre_context_private.hpp#L61) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
