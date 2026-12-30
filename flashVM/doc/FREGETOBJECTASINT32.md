# FREGetObjectAsInt32

[Русский](FREGETOBJECTASINT32.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Create a Number from int32_t](FRENEWOBJECTFROMINT32.md)

Read a signed offset or coordinate from a callback argument as a C
`int32_t`. FlashVM stores integers as `FRE_TYPE_NUMBER` and checks the
value before converting it.

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectAsInt32(FREObject object, int32_t *value);
```

Link with `flashvm`. Call synchronously on the callback thread with a live,
borrowed `object` handle. Pass a non-null `value` pointing to a writable
`int32_t`. On `FRE_OK`, `*value` holds a copy you can keep after the callback
returns. The handle expires with the callback.

A Number must be an exact integer in the inclusive range `-2147483648 … 2147483647`.
Negative zero becomes 0. Boolean false and true become 0 and 1 respectively.
A fraction, NaN, either infinity, an out-of-range integer,
ActionScript null or any String gives `FRE_TYPE_MISMATCH`. Use the
[unsigned reader](FREGETOBJECTASUINT32.md) for larger positive counts.

Failure leaves the output unchanged. `FRE_WRONG_THREAD` means there is no
active callback on this thread. A null output pointer gives
`FRE_INVALID_ARGUMENT`. A stale or foreign non-null handle gives
`FRE_INVALID_OBJECT`.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

In a callback, test whether the first argument is a negative offset.
The [Boolean result](FRENEWOBJECTFROMBOOL.md) is true for -12 and false
for -0. A missing argument, a value such as 1.5 or a failed result
allocation returns ActionScript null.

```c
int32_t offset;
FREObject result;
if (argc == 0 || FREGetObjectAsInt32(argv[0], &offset) != FRE_OK)
{
    return NULL;
}
if (FRENewObjectFromBool(offset < 0, &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Check the type](FREGETOBJECTTYPE.md) · [Declaration](../include/flashvm/fre_values.h) · [Implementation](../src/capi/fre_integers.cpp) · [AIR reference](https://docs.ruffle.rs/en_US/air/extensions/WSb464b1207c184b14-3cc0068d12938aa99c0-8000.html)
