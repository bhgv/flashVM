# fvm_avm1_set_file_host

[Русский](FVM_AVM1_SET_FILE_HOST.ru.md) · [AVM1](AVM1_HOST_SERVICES.md)

```c
FVM_Result fvm_avm1_set_file_host(FVM_Context *context, FVM_AVM1FileHost callback, void *userdata);
```

Bind a chooser and transport callback on the live context owner. FlashVM borrows callback and userdata. Pass null for both to disable requests. The callback sees only the current request view and borrows the destination. Copy any retained view fields and explicitly pin a destination that will receive updates after return. Replacing a binding invalidates its tokens and serials. The old host owns cleanup and releases its pins.

Returns [FVM_OK](../include/flashvm/flashvm.h#L44) on success or [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) when the context is unavailable, an incomplete callback binding is supplied or a host request is active.

[C ABI](../include/flashvm/avm1_file_reference.h) · [Source / Исходник](../src/standard/file_reference.cpp)

The legacy setter installs zero optional capabilities; use [fvm_avm1_set_file_host_ex](FVM_AVM1_SET_FILE_HOST_EX.md) for AS3 local file loading.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_file_host` | function | [include/flashvm/avm1_file_reference.h:93](../include/flashvm/avm1_file_reference.h#L93) |
| `fvm_avm1_set_file_host_ex` | function | [include/flashvm/avm1_file_reference.h:102](../include/flashvm/avm1_file_reference.h#L102) |
| `FVM_AVM1FileHost` | callback typedef | [include/flashvm/avm1_file_reference.h:86](../include/flashvm/avm1_file_reference.h#L86) |
| `FVM_Context` | struct | [src/core/runtime.hpp:374](../src/core/runtime.hpp#L374) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
