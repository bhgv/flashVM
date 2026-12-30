# FREReleaseByteArray

[Русский](FRERELEASEBYTEARRAY.ru.md) · [FRE adapter](FRE_ADAPTER.md#byte-array) · [C API](API_INDEX.md) · [Acquire](FREACQUIREBYTEARRAY.md)

Write a pending ByteArray edit back to AVM2 and end exclusive access.

```c
#include "flashvm/fre_values.h"

FREResult FREReleaseByteArray(FREObject object);
```

Link with `flashvm`. Call once per successful [acquisition](FREACQUIREBYTEARRAY.md)
on the same thread, even for an empty or unchanged array. Pass the original
token. Two arguments referring to the same ByteArray have distinct tokens.

On `FRE_OK`, FlashVM copies exactly the original number of bytes, frees the
temporary copy and restores its budget. Changing the descriptor fields
cannot redirect or resize the write. Array identity, length, position, endian
and objectEncoding are preserved. The pointer expires immediately. The token
remains usable until callback return. A later exception cannot undo a
successful release.

| Failure | Reason |
| --- | --- |
| `FRE_WRONG_THREAD` | No callback on this thread. |
| `FRE_INVALID_OBJECT` | A stale or foreign non-null token. |
| `FRE_TYPE_MISMATCH` | A primitive, including null. |
| `FRE_ILLEGAL_STATE` | No acquisition, different ByteArray token, or storage no longer local, complete and of the original size. |

Failure writes nothing. Any existing view remains active so you can retry
with the correct token. Returning with a live view fails the invocation
with [`FVM_ERROR`](../include/flashvm/flashvm.h#L45). On normal or exceptional exit FlashVM discards all
unreleased edits. Never use a saved pointer after exit.

## Example

In the [registered callback](FVM_FRE_CONTEXT_CREATE.md), report the last
byte as a [Number](FRENEWOBJECTFROMUINT32.md). Save the byte locally and create the result **after**
releasing. An empty array returns null after a matching release.

```c
FREByteArray view;
FREObject result;
uint32_t last = 0;
if (!argc || FREAcquireByteArray(argv[0], &view) != FRE_OK)
{
    return NULL;
}
if (view.length)
{
    last = view.bytes[view.length - 1];
}
if (FREReleaseByteArray(argv[0]) != FRE_OK || !view.length)
{
    return NULL;
}
return FRENewObjectFromUint32(last, &result) == FRE_OK ? result : NULL;
```

[Declaration](../include/flashvm/fre_values.h#L149) · [FREByteArray](../include/flashvm/fre_values.h#L127) · [FREResult](../include/flashvm/fre_values.h#L22) · [Implementation](../src/capi/fre_byte_array.cpp) · [AIR test](../tests/fre_byte_array.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
<!-- source-links:end -->
