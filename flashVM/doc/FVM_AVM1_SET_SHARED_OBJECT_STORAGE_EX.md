# fvm_avm1_set_shared_object_storage_ex

[Русский](FVM_AVM1_SET_SHARED_OBJECT_STORAGE_EX.ru.md) · [Local SharedObject](AVM1_SHARED_OBJECT.md)

Register a local SharedObject store and choose the reference numbering for
all AMF0 SOL files supplied by that store. Call on the context owner before
scripts open their first local object.

```c
FVM_Result fvm_avm1_set_shared_object_storage_ex(FVM_Context *context,
    FVM_AVM1SharedObjectStorage storage, void *userdata, unsigned int format);
```

| Format | Reference numbering |
| --- | --- |
| [`FVM_AVM1_SHARED_SOL_FLASHVM`](../include/flashvm/avm1_shared_object.h#L17) | The first nested object or array uses index zero. XML documents are encoded independently. This matches the original storage registration. |
| [`FVM_AVM1_SHARED_SOL_ADOBE`](../include/flashvm/avm1_shared_object.h#L18) | Index zero is reserved for the implicit `data` object. Nested objects, arrays and XML documents share the subsequent indices. Dates are encoded independently. Fields pointing at `data` use the unsupported-value marker and restore as undefined. |

Supply a live `context`. `storage` and `userdata` follow the synchronous
callback, borrowed buffer and lifetime rules of
[fvm_avm1_set_shared_object_storage](FVM_AVM1_SET_SHARED_OBJECT_STORAGE.md).
Both null arguments select session-only data. The function returns [`FVM_OK`](../include/flashvm/flashvm.h#L44)
on successful registration. It returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for an unknown
format or an invalid context or binding under the original registration rules.

Both formats use the same TCSO header. Some valid records have identical file
bytes and different references. Determine the format from the store's origin
and use that format for reads, writes and implicit saves at context shutdown.

[C ABI](../include/flashvm/avm1_shared_object.h) · [Registration](../src/standard/shared/shared_storage.cpp) · [Desktop test](../frontend/tests/shared_object_storage.py)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_shared_object_storage` | function | [include/flashvm/avm1_shared_object.h:53](../include/flashvm/avm1_shared_object.h#L53) |
| `fvm_avm1_set_shared_object_storage_ex` | function | [include/flashvm/avm1_shared_object.h:60](../include/flashvm/avm1_shared_object.h#L60) |
| `FVM_AVM1_SHARED_SOL_ADOBE` | macro / define | [include/flashvm/avm1_shared_object.h:18](../include/flashvm/avm1_shared_object.h#L18) |
| `FVM_AVM1_SHARED_SOL_FLASHVM` | macro / define | [include/flashvm/avm1_shared_object.h:17](../include/flashvm/avm1_shared_object.h#L17) |
| `FVM_AVM1SharedObjectStorage` | callback typedef | [include/flashvm/avm1_shared_object.h:46](../include/flashvm/avm1_shared_object.h#L46) |
| `FVM_Context` | struct | [src/core/runtime.hpp:344](../src/core/runtime.hpp#L344) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
