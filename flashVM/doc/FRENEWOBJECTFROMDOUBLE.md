# FRENewObjectFromDouble

[Русский](FRENEWOBJECTFROMDOUBLE.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Read a Number](FREGETOBJECTASDOUBLE.md)

Create a temporary ActionScript Number from a C `double` so a trusted native
callback can return the result of a calculation to FlashVM.

```c
#include "flashvm/fre_values.h"

FREResult FRENewObjectFromDouble(double value, FREObject *object);
```

Link with `flashvm`. Call synchronously on the callback thread. Pass the
number by value and supply a writable, non-null `object` slot. On `FRE_OK`,
the slot receives a handle managed by the adapter. Return it or pass it to
another FRE helper during the call. Do not free it or keep it for later calls.

Failure preserves the output. A thread with no active callback receives
`FRE_WRONG_THREAD`. A null output pointer gives `FRE_INVALID_ARGUMENT`.
An allocation failure or the [call budget](FRE_ADAPTER.md) being exceeded
gives `FRE_INSUFFICIENT_MEMORY`. Reserving a handle may briefly wait for the
registry lock. If no more handle identifiers are available, the function
returns `FRE_ILLEGAL_STATE`.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

The [counter callback](FVM_FRE_CONTEXT_CREATE.md) returns the number of arguments it received. With
three arguments, ActionScript receives 3. If creation fails it receives null.

```c
FREObject count;
if (FRENewObjectFromDouble((double)argc, &count) != FRE_OK)
{
    return NULL;
}
return count;
```

[Check the type](FREGETOBJECTTYPE.md) · [Declaration](../include/flashvm/fre_values.h#L75) · [Implementation](../src/capi/fre_values.cpp)
