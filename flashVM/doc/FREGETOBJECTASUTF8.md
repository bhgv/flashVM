# FREGetObjectAsUTF8

[Русский](FREGETOBJECTASUTF8.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Create a String](FRENEWOBJECTFROMUTF8.md)

Borrow UTF-8 bytes from an ActionScript String inside a trusted native callback.
The returned length **includes the final zero byte**. For an empty string the
length is 1. Embedded zero bytes are part of the text.

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectAsUTF8(FREObject object, uint32_t *length,
    const uint8_t **value);
```

Link with `flashvm`. Call synchronously on the callback thread with a live
`object` handle. Supply separate, non-null, writable outputs. On `FRE_OK`,
`length` receives the number of bytes and `value` receives a pointer to the
adapter's read-only data. Copy the bytes before the next FRE call or returning
from the callback if you need them later. Never free this pointer.

Failure leaves both outputs unchanged. `FRE_WRONG_THREAD` means this thread
has no active callback. A missing output gives `FRE_INVALID_ARGUMENT`. A
non-null handle outside this invocation gives `FRE_INVALID_OBJECT`. Null or
a non-string value gives `FRE_TYPE_MISMATCH`.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

Return the UTF-8 payload size as a [Number](FRENEWOBJECTFROMDOUBLE.md).
For the text `A` followed by a zero byte and `B`, the result is 3. Using
`strlen` would lose the second half. On error the callback returns null.

```c
const uint8_t *bytes;
uint32_t length;
FREObject result;
if (argc == 0 || FREGetObjectAsUTF8(argv[0], &length, &bytes) != FRE_OK)
{
    return NULL;
}
if (FRENewObjectFromDouble((double)(length - 1), &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Check the type](FREGETOBJECTTYPE.md) · [Declaration](../include/flashvm/fre_values.h#L93) · [Implementation](../src/capi/fre_values.cpp)
