# FREGetObjectAsBool

[Русский](FREGETOBJECTASBOOL.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Create a Boolean](FRENEWOBJECTFROMBOOL.md)

Read a Boolean argument from a trusted native callback. A Number with value
1 and a String containing "true" both fail the type check.

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectAsBool(FREObject object, uint32_t *value);
```

Link with `flashvm`. This synchronous call borrows `object` from the current
callback. Supply a writable, non-null 32-bit unsigned integer pointer for
`value`. On `FRE_OK`, the copied value is 0 for false or 1 for true. You can
keep the copy after the callback returns. The handle expires with the call.

The output stays unchanged on failure. `FRE_WRONG_THREAD` means this thread
has no active callback. `FRE_INVALID_ARGUMENT` means a null output pointer.
`FRE_INVALID_OBJECT` indicates a non-null handle outside this invocation.
`FRE_TYPE_MISMATCH` indicates null or any non-Boolean value.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

Invert a Boolean. Passing true returns false. Missing or invalid input and
failure to create the result return null.

```c
uint32_t flag;
FREObject result;
if (argc == 0 || FREGetObjectAsBool(argv[0], &flag) != FRE_OK)
{
    return NULL;
}
if (FRENewObjectFromBool(!flag, &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Check the type](FREGETOBJECTTYPE.md) · [Declaration](../include/flashvm/fre_values.h#L80) · [Implementation](../src/capi/fre_values.cpp)
