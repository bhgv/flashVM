# FREGetObjectAsDouble

[Русский](FREGETOBJECTASDOUBLE.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Create a Number](FRENEWOBJECTFROMDOUBLE.md)

Read an ActionScript Number as a C `double`. Use this when a trusted native
callback needs to calculate with an argument supplied by FlashVM.

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectAsDouble(FREObject object, double *value);
```

Link with `flashvm`. Call synchronously on the thread executing the callback.
Pass a live, borrowed `object` handle and a writable, non-null `value` pointer.
On `FRE_OK`, the caller owns the copied number and can keep it after the
callback returns. The handle expires with the call.

Failure preserves the output. `FRE_WRONG_THREAD` means there is no active
callback on this thread. A null output pointer gives `FRE_INVALID_ARGUMENT`.
A non-null handle outside this invocation gives `FRE_INVALID_OBJECT`.
Null, a Boolean or a String gives `FRE_TYPE_MISMATCH`. No implicit numeric
conversion takes place.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

Inside a callback, return twice the first argument. A missing or nonnumeric
argument or a failed result allocation returns ActionScript null.

```c
double input;
FREObject result;
if (argc == 0 || FREGetObjectAsDouble(argv[0], &input) != FRE_OK)
{
    return NULL;
}
if (FRENewObjectFromDouble(2.0 * input, &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Check the type](FREGETOBJECTTYPE.md) · [Declaration](../include/flashvm/fre_values.h#L70) · [Implementation](../src/capi/fre_values.cpp)
