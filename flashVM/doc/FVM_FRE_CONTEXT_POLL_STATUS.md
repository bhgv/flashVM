# fvm_fre_context_poll_status

[Русский](FVM_FRE_CONTEXT_POLL_STATUS.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Post a status](FREDISPATCHSTATUSEVENTASYNC.md)

[R55 · Asynchronous FRE events for AVM2](FVM_FRE_CONTEXT_DISPATCH_STATUS.md)

Remove the oldest pending event from one extension context and copy it to
the host. Each context has an independent FIFO with room for 64 events
([`FVM_FRE_STATUS_LIMIT`](../include/flashvm/fre.h#L157)).

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_context_poll_status(FVM_FREContext *context,
    FVM_FREStatus *out);
```

Link with `flashvm`. Call synchronously on the owner thread, outside any
extension callback. Pass the live host handle `context` returned by
[fvm_fre_context_create](FVM_FRE_CONTEXT_CREATE.md). The worker uses a
separate `FREContext` token for posting. Never cast between these handles.
Provide a non-null pointer `out` to a writable [`FVM_FREStatus`](../include/flashvm/fre.h#L163).

On [`FVM_OK`](../include/flashvm/flashvm.h#L44) the call consumes exactly one event. The caller owns the copy.
The `code` and `level` fields are inline `char` arrays. Each holds up to
4,096 UTF-8 bytes ([`FVM_FRE_STATUS_TEXT_LIMIT`](../include/flashvm/fre.h#L158)) plus a terminating zero.
No field needs a separate allocation or release. A copy remains usable
after [context disposal](FVM_FRE_CONTEXT_DISPOSE.md).

Polling never waits for a new event. An empty queue gives [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49).
A null argument, a busy owner or a context detached by VM destruction gives
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Failure leaves `*out` unchanged. Read pending events
before teardown if you need them. Never use a disposed host handle.

## Example

Call this helper once per host update on the owner thread. With only the
[worker's example event](FREDISPATCHSTATUSEVENTASYNC.md) queued, the first
call prints `job.done info`. The next call returns [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) unless
another event has arrived.

```c
#include <stdio.h>

FVM_Result poll_once(FVM_FREContext *context)
{
    FVM_FREStatus event;
    FVM_Result status = fvm_fre_context_poll_status(context, &event);
    if (status == FVM_OK)
    {
        printf("%s %s\n", event.code, event.level);
    }
    return status;
}
```

On an empty queue, continue the host loop. On [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47),
check the handle and call site before polling again. The helper only uses
the output on success, so it never prints stale data.

[Declaration](../include/flashvm/fre.h) · [Implementation](../src/capi/fre_status.cpp) · [Test](../tests/fre_status.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_context_poll_status` | function | [include/flashvm/fre.h:182](../include/flashvm/fre.h#L182) |
| `FVM_FRE_STATUS_LIMIT` | macro / define | [include/flashvm/fre.h:157](../include/flashvm/fre.h#L157) |
| `FVM_FRE_STATUS_TEXT_LIMIT` | macro / define | [include/flashvm/fre.h:158](../include/flashvm/fre.h#L158) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:47](../src/capi/fre_context_private.hpp#L47) |
| `FVM_FREStatus` | struct | [include/flashvm/fre.h:163](../include/flashvm/fre.h#L163) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
