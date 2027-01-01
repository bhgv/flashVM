# FRESetArrayLength

**0.3127.** [FRENewObject](FRENEWOBJECT.md#vector) creates typed vectors. Read and write length and fixed through properties. When fixed is true, the length is protected and existing elements remain writable.

[Русский](FRESETARRAYLENGTH.ru.md) · [FRE](FRE_ADAPTER.md#collections) · [API](API_INDEX.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-array.md)

```c
#include "flashvm/fre_values.h"
FREResult FRESetArrayLength(FREObject arrayOrVector, uint32_t length);
```

Set length in elements (uint32_t). Array growth is sparse: it does not fill
holes or allocate one slot per element. Shrinking drops the own indices at
or above length after checking all affected slots and descriptors. An Array
with a read-only length or a nondeletable affected index refuses with
FRE_READ_ONLY without truncation. Alternate indexed accessors, named data,
watchers or special attributes in the affected range may refuse with
FRE_ILLEGAL_STATE. Named non-indexed properties remain intact.

Vector is dense. Shrinking discards trailing cells, growth initializes
numeric elements to zero and reference elements to null; fixed Vector
returns FRE_READ_ONLY even for an unchanged length. Resize respects the
existing vector memory and execution budgets plus the remaining FRE budget.
It charges sizeof([FVM_Value](../include/flashvm/value.h#L26)) times the new length when reallocation is needed,
otherwise times the absolute length change. Excess memory yields
FRE_INSUFFICIENT_MEMORY, and exhausted work/cancellation yields FRE_ILLEGAL_STATE.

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
if (argc != 1 || FRESetArrayLength(argv[0], 2) != FRE_OK)
{
    return NULL;
}
return argv[0];
```

[FREGetArrayLength](FREGETARRAYLENGTH.md) · [FREGetArrayElementAt](FREGETARRAYELEMENTAT.md) · [FRESetArrayElementAt](FRESETARRAYELEMENTAT.md)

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
