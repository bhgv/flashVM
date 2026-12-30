# FRENewObjectFromUTF8

[Русский](FRENEWOBJECTFROMUTF8.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Read a String](FREGETOBJECTASUTF8.md)

Copy UTF-8 text into a temporary ActionScript String in a trusted native
callback. The byte count **includes the final zero byte**.

```c
#include "flashvm/fre_values.h"

FREResult FRENewObjectFromUTF8(uint32_t length, const uint8_t *value,
    FREObject *object);
```

Link with `flashvm`. Call synchronously on the callback thread. Supply a
non-null `value` buffer readable for exactly `length` bytes and a non-null
writable `object` slot. The last byte must be zero. All earlier bytes must
form valid UTF-8 and can include zero bytes. For an empty string, pass a
single zero byte and length 1.

On `FRE_OK`, the caller can release its input and return the new handle or
pass it to another FRE helper in the current call. The adapter owns the handle.
Do not free it or keep it after the callback returns.

On failure, the output stays unchanged. `FRE_WRONG_THREAD` indicates no active
callback on this thread. Null pointers, length 0, a missing terminator or
invalid UTF-8 give `FRE_INVALID_ARGUMENT`. The [call budget](FRE_ADAPTER.md)
includes the copied bytes and terminator. The adapter checks this budget
before reading the terminator or validating UTF-8. Exceeding it or failing an
allocation gives `FRE_INSUFFICIENT_MEMORY`. Reserving a handle may briefly wait
for the registry lock. Exhausted handle identifiers give `FRE_ILLEGAL_STATE`.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

The C literal contains an embedded zero and a final zero. Its four bytes
produce a three-character string in ActionScript. The callback returns null
if creation fails.

```c
const uint8_t text[] = "A\0B";
FREObject result;
if (FRENewObjectFromUTF8((uint32_t)sizeof(text), text, &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Check the type](FREGETOBJECTTYPE.md) · [Declaration](../include/flashvm/fre_values.h#L100) · [Implementation](../src/capi/fre_values.cpp)
