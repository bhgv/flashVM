# FREGetArrayLength

**0.3127.** [FRENewObject](FRENEWOBJECT.md#vector) creates typed vectors. Read and write length and fixed through properties. When fixed is true, the length is protected and existing elements remain writable.

[Русский](FREGETARRAYLENGTH.ru.md) · [FRE](FRE_ADAPTER.md#collections) · [API](API_INDEX.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-array.md)

```c
#include "flashvm/fre_values.h"
FREResult FREGetArrayLength(FREObject arrayOrVector, uint32_t *length);
```

Read the logical number of cells in a native local Array or Vector. Array holes
count toward length. This is not a count of occupied cells. The length output
is a writable uint32_t measured in elements, not bytes, and is modified only
on success. Zero denotes an empty collection.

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
uint32_t count;
if (argc != 1 || FREGetArrayLength(argv[0], &count) != FRE_OK)
{
    return NULL;
}
{
    FREObject result;
    return FRENewObjectFromUint32(count, &result) == FRE_OK ? result : NULL;
}
```

[FREGetArrayElementAt](FREGETARRAYELEMENTAT.md) · [FRESetArrayLength](FRESETARRAYLENGTH.md) · [FRESetArrayElementAt](FRESETARRAYELEMENTAT.md)

[Declaration / Объявление](../include/flashvm/fre_values.h) · [Implementation / Реализация](../src/capi/fre_collection_calls.cpp) · [Storage / Хранилище](../src/capi/fre_collections.cpp) · [Tests / Проверки](../tests/fre_collections.cpp)
