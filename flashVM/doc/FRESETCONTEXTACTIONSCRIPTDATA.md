# FRESetContextActionScriptData

[Русский](FRESETCONTEXTACTIONSCRIPTDATA.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Read the value](FREGETCONTEXTACTIONSCRIPTDATA.md)

Save a primitive ActionScript value for later calls on the same extension
context. Each context has its own value, independent of its
[native pointer](FRESETCONTEXTNATIVEDATA.md).

```c
#include "flashvm/fre.h"

FREResult FRESetContextActionScriptData(FREContext context, FREObject value);
```

Link with `flashvm`. Call synchronously from a context initializer, an
extension function or a context finalizer. Use the exact `context` passed to
the active callback on this thread. The finalizer retains access during
[explicit disposal](FVM_FRE_CONTEXT_DISPOSE.md) even after VM teardown.

FlashVM accepts a Number, Boolean or String handle from the current callback
in `value`. Pass NULL to restore the initial ActionScript null. On `FRE_OK`
the context owns an independent copy until replacement, clearing or disposal.
The original handle expires when the callback returns. The adapter preserves
embedded zero bytes in strings. Only a String copy costs additional bytes
from the [call budget](FRE_ADAPTER.md), including the final zero byte.

Failure keeps the previous value. With no active context on this thread the
result is `FRE_WRONG_THREAD`. A null or different context during a callback
gives `FRE_INVALID_ARGUMENT`. A stale or foreign non-null value handle gives
`FRE_INVALID_OBJECT`. Allocation failure or exceeding the remaining budget
gives `FRE_INSUFFICIENT_MEMORY`.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`. Trying to save a ByteArray
after release gives `FRE_TYPE_MISMATCH`.

## Example

In an extension function, [create a String](FRENEWOBJECTFROMUTF8.md) using
all four bytes of the literal, including its terminator. Save it and return
the temporary handle to the current caller. Either failure returns null.

```c
const uint8_t text[] = "A\0B";
FREObject value;
if (FRENewObjectFromUTF8((uint32_t)sizeof(text), text, &value) != FRE_OK ||
    FRESetContextActionScriptData(context, value) != FRE_OK)
{
    return NULL;
}
return value;
```

A [later call](FREGETCONTEXTACTIONSCRIPTDATA.md) can read all three payload
bytes. To clear the saved copy, call `FRESetContextActionScriptData(context, NULL)`
and check for `FRE_OK`. No manual deallocation is necessary.

[Declaration](../include/flashvm/fre.h) · [Implementation](../src/capi/fre_script_data.cpp) · [AIR reference](https://docs.ruffle.rs/en_US/air/extensions/WS29f3309f46569b4e-4cb623c712ab5e02628-7fff.html)
