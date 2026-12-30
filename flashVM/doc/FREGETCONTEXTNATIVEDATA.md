# FREGetContextNativeData

[Русский](FREGETCONTEXTNATIVEDATA.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Set or clear the pointer](FRESETCONTEXTNATIVEDATA.md)

Read the native state shared by the trusted callbacks of one extension context.
Different contexts of the same extension have independent slots.

```c
#include "flashvm/fre.h"

FREResult FREGetContextNativeData(FREContext context, void **out);
```

Link with `flashvm`. Call synchronously inside a context initializer, an
extension function or a context finalizer. Use the exact `context` passed to
the active callback on this thread. Pass a non-null pointer `out` to a
writable `void *` variable.

On `FRE_OK`, `*out` borrows the current pointer. It is NULL initially or after
an explicit clear. Reading the pointer does not extend the lifetime of the
data. Its owner must release any resources, usually in the context finalizer.

`FRE_WRONG_THREAD` means there is no active extension context on this thread.
While a context is active, a missing or different context or a null output
pointer gives `FRE_INVALID_ARGUMENT`. Failure leaves the output unchanged.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

In the context finalizer, release the counter allocated in the
[initializer example](FRESETCONTEXTNATIVEDATA.md). Include `<stdlib.h>` for
`free`. This example assumes that the context exclusively owns the allocation.

```c
void *state;
if (FREGetContextNativeData(context, &state) == FRE_OK)
{
    free(state);
}
```

A cleared slot is harmless because `free(NULL)` is valid. Do not free a shared
pointer supplied by an extension owner under a different ownership contract.

[Declaration](../include/flashvm/fre.h#L104) · [Implementation](../src/capi/fre_context.cpp)
