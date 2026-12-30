# FRENewObjectFromUint32

[Русский](FRENEWOBJECTFROMUINT32.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Read a uint32_t](FREGETOBJECTASUINT32.md)

Return an unsigned 32-bit C integer to FlashVM as a temporary ActionScript
Number. The adapter represents every `uint32_t` exactly.
[FREGetObjectType](FREGETOBJECTTYPE.md) reports `FRE_TYPE_NUMBER`.
FlashVM has no separate integer tag.

```c
#include "flashvm/fre_values.h"

FREResult FRENewObjectFromUint32(uint32_t value, FREObject *object);
```

Link with `flashvm`. Call synchronously on the callback thread. Pass
`value` by value in the inclusive range `0 … 4294967295`. Supply a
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

Return the largest unsigned 32-bit value. ActionScript receives the
Number 4294967295. The [unsigned reader](FREGETOBJECTASUINT32.md) accepts
it and the [signed reader](FREGETOBJECTASINT32.md) gives `FRE_TYPE_MISMATCH`.
If allocation fails, this example returns null.

```c
uint32_t maximum = 4294967295UL;
FREObject result;
if (FRENewObjectFromUint32(maximum, &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Declaration](../include/flashvm/fre_values.h) · [Implementation](../src/capi/fre_integers.cpp) · [AIR reference](https://docs.ruffle.rs/en_US/air/extensions/WSb464b1207c184b147214de1c12938d33cce-8000.html)
