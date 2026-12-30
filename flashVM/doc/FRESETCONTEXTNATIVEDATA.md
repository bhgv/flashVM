# FRESetContextNativeData

[Русский](FRESETCONTEXTNATIVEDATA.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Read the pointer](FREGETCONTEXTNATIVEDATA.md)

Associate a native state pointer with one extension context so that its
trusted callbacks can share state across calls.

```c
#include "flashvm/fre.h"

FREResult FRESetContextNativeData(FREContext context, void *data);
```

Link with `flashvm`. Call synchronously from a context initializer, an extension
function or a context finalizer. Use the exact `context` passed to the active
callback on this thread. FlashVM accepts NULL for `data` to clear the slot,
which is initially empty.

On `FRE_OK`, the slot contains `data`. The adapter borrows the pointer and
does not copy, trace or release the data. The caller must keep it alive and
manage the previous allocation when replacing or clearing a pointer. Never
store an invocation-scoped `FREObject` here for later use.

`FRE_WRONG_THREAD` means there is no active extension context on this thread.
With an active context, a null or different context gives
`FRE_INVALID_ARGUMENT`. Failure preserves the previous pointer.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

Inside the [initializer of a new context](FVM_FRE_CONTEXT_CREATE.md), allocate an optional counter starting
at zero. Include `<stdlib.h>`. On allocation failure the slot stays empty.
If registration fails, release the unused counter immediately.

```c
unsigned int *counter = (unsigned int *)calloc(1, sizeof(unsigned int));
if (counter && FRESetContextNativeData(context, counter) != FRE_OK)
{
    free(counter);
}
```

Continue setting up the function table. Callbacks that use the counter should
check for an empty slot. The [finalizer example](FREGETCONTEXTNATIVEDATA.md)
shows how to reclaim the registered allocation.

[Declaration](../include/flashvm/fre.h#L109) · [Implementation](../src/capi/fre_context.cpp)
