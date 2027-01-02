# FREDispatchStatusEventAsync

**0.3189 · Event-driven host.** [Register a wake](FVM_FRE_EXTENSION_STATUS_NOTIFY.md) for all instances of an extension and [read the pending count](FVM_FRE_EXTENSION_STATUS_PENDING.md) before sleeping.

**0.3107 · StatusEvent.** Each successful unpaused [fvm_advance](FVM_ADVANCE.md) with an active AIR root, even with zero elapsed time, delivers at most one queued status to an AS3-created ExtensionContext after normal playback work. The [dispatcher](../src/capi/fre_dispatch.cpp) rotates extensions and instances before entering a listener. Each instance retains FIFO order. No listener runs under the registry lock. The listener may call dispose, which drops all remaining messages on that instance. Listener errors propagate with the event consumed. Explicitly created host contexts still use [manual dispatch](FVM_FRE_CONTEXT_DISPATCH_STATUS.md). A direct movie clip step does not poll. [Regression](../tests/fre_air.cpp) covers pause, reentry, exceptions, self-disposal and three simultaneous queues.

[Русский](FREDISPATCHSTATUSEVENTASYNC.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Poll from the host](FVM_FRE_CONTEXT_POLL_STATUS.md)

[R55 · Asynchronous FRE events for AVM2](FVM_FRE_CONTEXT_DISPATCH_STATUS.md)

Post a status to one FlashVM extension context from **any thread**. A worker
can notify the owner that a job has finished without calling into the VM.

```c
#include "flashvm/fre.h"

FREResult FREDispatchStatusEventAsync(FREContext context,
    const uint8_t *code, const uint8_t *level);
```

Link with `flashvm`. Use the `FREContext` token received by the
[context initializer](FVM_FRE_CONTEXT_CREATE.md). If a worker needs it,
pass the token through a synchronized handoff. The token grants access to
this queue from entry into the initializer until disposal or VM detachment.
It does not keep the context alive. No active callback is required to post.

Pass non-null pointers to NUL-terminated UTF-8 strings. Each of `code` and
`level` can contain up to 4,096 bytes before the first zero
([`FVM_FRE_STATUS_TEXT_LIMIT`](../include/flashvm/fre.h#L166)). Agree on their meaning with the receiver.
Keep both buffers readable until return. On `FRE_OK` the adapter has copied
both strings into the context's own FIFO. The caller can reuse the buffers.
A successful post does not guarantee that the host will read the event.

Each context holds at most 64 pending events ([`FVM_FRE_STATUS_LIMIT`](../include/flashvm/fre.h#L165)).
A full queue returns `FRE_INSUFFICIENT_MEMORY` without waiting for space or
overwriting an older event. A null argument, invalid token, malformed UTF-8
or overlong field gives `FRE_INVALID_ARGUMENT`. Posts during the context
finalizer, after [disposal](FVM_FRE_CONTEXT_DISPOSE.md) or after VM
destruction also give `FRE_INVALID_ARGUMENT`. Failure adds no event.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

Pass the saved token to this helper when a job finishes. The two strings
are copied before the helper returns. The worker can release its own data
independently of the [host's next poll](FVM_FRE_CONTEXT_POLL_STATUS.md).

```c
FREResult post_done(FREContext token)
{
    const uint8_t code[] = "job.done";
    const uint8_t level[] = "info";
    return FREDispatchStatusEventAsync(token, code, level);
}
```

On `FRE_OK` the worker is done. If the queue is full, defer a retry until
the host has had time to drain it. Stop posting to a retired token.

[Declaration](../include/flashvm/fre.h) · [Implementation](../src/capi/fre_status.cpp) · [Test](../tests/fre_status.cpp) · [AIR reference](https://docs.ruffle.rs/en_US/air/extensions/WSb464b1207c184b14-62b8e11f12937b86be4-7ff5.html)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `FVM_FRE_STATUS_LIMIT` | macro / define | [include/flashvm/fre.h:165](../include/flashvm/fre.h#L165) |
| `FVM_FRE_STATUS_TEXT_LIMIT` | macro / define | [include/flashvm/fre.h:166](../include/flashvm/fre.h#L166) |
<!-- source-links:end -->
