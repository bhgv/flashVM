# FREGetArrayElementAt

**0.3127.** [FRENewObject](FRENEWOBJECT.md#vector) creates typed vectors. Read and write length and fixed through properties. When fixed is true, the length is protected and existing elements remain writable.

**0.3126.** [Matrix3D](FRECALLOBJECTMETHOD.md#matrix3d). decompose() returns a Vector.&lt;Vector3D&gt;. Its elements accept owner-local Vector3D values and null.

[Русский](FREGETARRAYELEMENTAT.ru.md) · [FRE](FRE_ADAPTER.md#collections) · [API](API_INDEX.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-array.md)

```c
#include "flashvm/fre_values.h"
FREResult FREGetArrayElementAt(FREObject arrayOrVector, uint32_t index, FREObject *value);
```

Read index (zero-based uint32_t) from the ordinary own indexed storage of a
local Array or the dense buffer of a local Vector. On success write a fresh
temporary token into the non-null value output. Array holes, out-of-length
indices and undefined elements produce a never-valid **non-null** token
with FRE_OK: calling FREGetObjectType on it gives FRE_INVALID_OBJECT.
Actual ActionScript null produces the null token, whose type is FRE_TYPE_NULL.
A Vector index at or beyond length fails with FRE_INVALID_ARGUMENT.

Read a supported object element into a token and then remove it from its
collection: it stays rooted until the callback exits. Its handle is charged
an additional sizeof([FVM_Value](../include/flashvm/value.h#L26)) for the root. Repeated reads allocate fresh
tokens; string bytes are counted including the NUL. Unsupported object types
or malformed argument strings are rejected rather than fabricated.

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
FREObject value;
if (argc != 1 || FREGetArrayElementAt(argv[0], 0, &value) != FRE_OK)
{
    return NULL;
}
{
    FREObjectType type;
    return FREGetObjectType(value, &type) == FRE_OK ? value : NULL;
}
```

[FREGetArrayLength](FREGETARRAYLENGTH.md) · [FRESetArrayLength](FRESETARRAYLENGTH.md) · [FRESetArrayElementAt](FRESETARRAYELEMENTAT.md)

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
