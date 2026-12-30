# FRENewObjectFromBool

[Русский](FRENEWOBJECTFROMBOOL.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Read a Boolean](FREGETOBJECTASBOOL.md)

Return a C condition as an ActionScript Boolean from a trusted native callback.

```c
#include "flashvm/fre_values.h"

FREResult FRENewObjectFromBool(uint32_t value, FREObject *object);
```

Link with `flashvm`. Pass 0 for false or any nonzero unsigned 32-bit `value`
for true. Supply a writable, non-null handle slot in `object`. On `FRE_OK`,
return the handle or use it in another FRE helper within this call. The adapter
owns the handle until the callback returns. Never free it or pass it to another
thread.

The operation is synchronous. Failure preserves the output. `FRE_WRONG_THREAD`
means there is no active callback on this thread. A null output pointer gives
`FRE_INVALID_ARGUMENT`. Exhausting the [call budget](FRE_ADAPTER.md) or
failing an allocation gives `FRE_INSUFFICIENT_MEMORY`. Reserving a handle may
briefly wait for the registry lock. Exhausting handle identifiers gives
`FRE_ILLEGAL_STATE`.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

Return true when the caller supplied at least one argument. Even one explicit
null counts as an argument. Return null if result creation fails.

```c
FREObject present;
if (FRENewObjectFromBool(argc, &present) != FRE_OK)
{
    return NULL;
}
return present;
```

[Check the type](FREGETOBJECTTYPE.md) · [Declaration](../include/flashvm/fre_values.h#L85) · [Implementation](../src/capi/fre_values.cpp)
