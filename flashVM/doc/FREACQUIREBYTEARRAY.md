# FREAcquireByteArray

[Русский](FREACQUIREBYTEARRAY.ru.md) · [FRE adapter](FRE_ADAPTER.md#byte-array) · [C API](API_INDEX.md) · [Release](FRERELEASEBYTEARRAY.md)

Read or edit a local AVM2 ByteArray passed to a native extension function.

```c
#include "flashvm/fre_values.h"

FREResult FREAcquireByteArray(FREObject object, FREByteArray *out);
```

Link with `flashvm`. Call synchronously on the callback thread with a current
argument token and a writable descriptor. On `FRE_OK`, `out->length` is the
full byte count regardless of position. `out->bytes` points to a writable
copy starting at offset zero. There is no terminator. An empty array gives
length zero and a NULL pointer. [Release](FRERELEASEBYTEARRAY.md) even an
empty array with the exact same token before the callback returns.

Until release, the adapter owns the copy and charges its length against the
[remaining call budget](FRE_ADAPTER.md#byte-array). Keep the pointer on this
thread. Never retain, resize or free it. While holding it, call only
`FREReleaseByteArray` in the FRE API. Check the [type](FREGETOBJECTTYPE.md)
and read other arguments before acquisition.

| Failure | Reason |
| --- | --- |
| `FRE_WRONG_THREAD` | No callback on this thread. |
| `FRE_ILLEGAL_STATE` | An existing ByteArray or BitmapData view, shared Worker storage or a private stream buffer. |
| `FRE_INVALID_ARGUMENT` | NULL output descriptor. |
| `FRE_INVALID_OBJECT` | A stale or foreign non-null token. |
| `FRE_TYPE_MISMATCH` | A primitive, including null. |
| `FRE_INSUFFICIENT_MEMORY` | Copy exceeds remaining budget or allocation fails. |

Failure leaves both fields unchanged and creates no new view.

The VM roots the argument for the duration of the call. Do not start
garbage collection from the callback.

## Example

Replace the body of the [registered callback](FVM_FRE_CONTEXT_CREATE.md)
with this C89 code. Given the bytes `01 00 FF`, it replaces the first byte
with `2A` and returns the same ByteArray. An empty input stays empty.

```c
FREByteArray view;
if (!argc || FREAcquireByteArray(argv[0], &view) != FRE_OK)
{
    return NULL;
}
if (view.length)
{
    view.bytes[0] = 0x2a;
}
return FREReleaseByteArray(argv[0]) == FRE_OK ? argv[0] : NULL;
```

[Declaration](../include/flashvm/fre_values.h#L140) · [FREByteArray](../include/flashvm/fre_values.h#L127) · [FREResult](../include/flashvm/fre_values.h#L22) · [Implementation](../src/capi/fre_byte_array.cpp) · [AIR test](../tests/fre_byte_array.cpp)
