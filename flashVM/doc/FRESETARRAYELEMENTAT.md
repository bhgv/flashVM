# FRESetArrayElementAt

**0.3127.** [FRENewObject](FRENEWOBJECT.md#vector) creates typed vectors. Read and write length and fixed through properties. When fixed is true, the length is protected and existing elements remain writable.

**0.3126.** [Matrix3D](FRECALLOBJECTMETHOD.md#matrix3d). decompose() returns a Vector.&lt;Vector3D&gt;. Its elements accept owner-local Vector3D values and null.

[Русский](FRESETARRAYELEMENTAT.ru.md) · [FRE](FRE_ADAPTER.md#collections) · [API](API_INDEX.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-array.md)

```c
#include "flashvm/fre_values.h"
FREResult FRESetArrayElementAt(FREObject arrayOrVector, uint32_t index, FREObject value);
```

Write one current callback token (including NULL for AS null) to the
zero-based uint32_t index. Array index 0xfffffffe is the last valid index;
0xffffffff is not an Array index. Assignment beyond the previous length
grows the sparse Array through index + 1. New slots cost sizeof([FVM_Value](../include/flashvm/value.h#L26))
from the callback budget. String writes copy counted UTF-8 bytes with the
terminator into VM storage. Existing indexed read-only attributes and read-only
length on growth give FRE_READ_ONLY. Alternate indexed descriptors or length
watchers refuse with FRE_ILLEGAL_STATE.

For Vector, replace a cell or append exactly at length if not fixed. Larger
indices return FRE_INVALID_ARGUMENT; appending to a fixed Vector gives
FRE_READ_ONLY. Numeric specializations require exact Number values (int and
uint require finite integral values in their respective 32-bit ranges).
String accepts String or null; Object and wildcard accept any currently
supported FRE value. Nested Vector must have the exact specialization;
BitmapData must be a local raster; other supported reference types accept
null, but arbitrary object tokens are not admitted yet. A mismatched type
gives FRE_TYPE_MISMATCH. No script conversion or reentrant accessor invocation
occurs. Growth uses the same bounds as FRESetArrayLength.


Link with flashvm; use only on the active callback thread. FRE_WRONG_THREAD
outside a call, FRE_ILLEGAL_STATE while a ByteArray/BitmapData view is held
or the native state is unsupported, FRE_INVALID_OBJECT for a stale/foreign
non-null token, FRE_TYPE_MISMATCH for non-collections, FRE_INSUFFICIENT_MEMORY
on allocation failure. Null required output pointers give FRE_INVALID_ARGUMENT.
FRE_OK on success. This is a source-level local native collection adapter:
authored Array subclasses, inherited index getters and arbitrary objects
are not implemented here. Never preserve tokens across callbacks.

## Example

Body of a registered C89 callback; returns null on failure.

```c
FREObject count;
if (argc != 1 || FRENewObjectFromInt32(42, &count) != FRE_OK ||
    FRESetArrayElementAt(argv[0], 0, count) != FRE_OK)
{
    return NULL;
}
return argv[0];
```

[FREGetArrayLength](FREGETARRAYLENGTH.md) · [FREGetArrayElementAt](FREGETARRAYELEMENTAT.md) · [FRESetArrayLength](FRESETARRAYLENGTH.md)

[Declaration / Объявление](../include/flashvm/fre_values.h) · [Implementation / Реализация](../src/capi/fre_collection_calls.cpp) · [Storage / Хранилище](../src/capi/fre_collections.cpp) · [Tests / Проверки](../tests/fre_collections.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
