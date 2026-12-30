# FREGetObjectAsUint32

[Русский](FREGETOBJECTASUINT32.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Create a Number from uint32_t](FRENEWOBJECTFROMUINT32.md)

Read a nonnegative count or index from a callback argument as a C
`uint32_t`. FlashVM stores integers as `FRE_TYPE_NUMBER` and checks the
value before converting it.

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectAsUint32(FREObject object, uint32_t *value);
```

Link with `flashvm`. Call synchronously on the callback thread with a live,
borrowed `object` handle. Pass a non-null `value` pointing to a writable
`uint32_t`. On `FRE_OK`, `*value` holds a copy you can keep after the callback
returns. The handle expires with the callback.

A Number must be an exact integer in the inclusive range `0 … 4294967295`.
Negative zero becomes 0. Boolean false and true become 0 and 1 respectively.
A fraction, NaN, either infinity, a negative number, an out-of-range integer,
ActionScript null or any String gives `FRE_TYPE_MISMATCH`. Use the
[signed reader](FREGETOBJECTASINT32.md) for negative offsets.

Failure leaves the output unchanged. `FRE_WRONG_THREAD` means there is no
active callback on this thread. A null output pointer gives
`FRE_INVALID_ARGUMENT`. A stale or foreign non-null handle gives
`FRE_INVALID_OBJECT`.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

In a callback, convert the first argument from whole seconds to completed
minutes. The [result](FRENEWOBJECTFROMUINT32.md) for 125 is 2. Passing
125.5 or -1 fails before division. A missing argument or a failed FRE
operation returns ActionScript null.

```c
uint32_t seconds;
FREObject minutes;
if (argc == 0 || FREGetObjectAsUint32(argv[0], &seconds) != FRE_OK)
{
    return NULL;
}
if (FRENewObjectFromUint32(seconds / 60U, &minutes) != FRE_OK)
{
    return NULL;
}
return minutes;
```

[Check the type](FREGETOBJECTTYPE.md) · [Declaration](../include/flashvm/fre_values.h) · [Implementation](../src/capi/fre_integers.cpp) · [AIR reference](https://docs.ruffle.rs/en_US/air/extensions/WSb464b1207c184b147369a19812938b30242-8000.html)
