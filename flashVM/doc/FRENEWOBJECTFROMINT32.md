# FRENewObjectFromInt32

[Русский](FRENEWOBJECTFROMINT32.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Read an int32_t](FREGETOBJECTASINT32.md)

Return a signed 32-bit C integer to FlashVM as a temporary ActionScript
Number. The adapter represents every `int32_t` exactly.
[FREGetObjectType](FREGETOBJECTTYPE.md) reports `FRE_TYPE_NUMBER`.
FlashVM has no separate integer tag.

```c
#include "flashvm/fre_values.h"

FREResult FRENewObjectFromInt32(int32_t value, FREObject *object);
```

Link with `flashvm`. Call synchronously on the callback thread. Pass
`value` by value in the inclusive range `-2147483648 … 2147483647`. Supply a
non-null `object` pointing to a writable `FREObject` variable. On `FRE_OK`,
`*object` receives a handle owned by the adapter. Return the handle or use
it with another FRE helper inside this callback. Do not free it or keep it
for another call.

Failure leaves the output unchanged. A thread with no active callback
receives `FRE_WRONG_THREAD`. A null output pointer gives
`FRE_INVALID_ARGUMENT`. An allocation failure or exceeding the
[call budget](FRE_ADAPTER.md) gives `FRE_INSUFFICIENT_MEMORY`. Reserving a
handle may briefly wait for the registry lock. Exhausting handle identifiers
gives `FRE_ILLEGAL_STATE`.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

Return a negative offset from an extension function. ActionScript receives
the Number -12. A later callback can read it with
[FREGetObjectAsInt32](FREGETOBJECTASINT32.md). If allocation fails, this
example returns null.

```c
int32_t offset = -12;
FREObject result;
if (FRENewObjectFromInt32(offset, &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Declaration](../include/flashvm/fre_values.h) · [Implementation](../src/capi/fre_integers.cpp) · [AIR reference](https://docs.ruffle.rs/en_US/air/extensions/WSb464b1207c184b141d31980e12938cef3a0-8000.html)
