# fvm_avm1_file_list_select

[Русский](FVM_AVM1_FILE_LIST_SELECT.ru.md) · [AVM1](AVM1_HOST_SERVICES.md)

```c
FVM_Result fvm_avm1_file_list_select(FVM_Context *context, FVM_Object *list, unsigned long serial, const FVM_AVM1FileSelection *entries, unsigned int count);
```

Deliver a multiple-file chooser result to its pinned FileReferenceList on the context owner. Pass a borrowed array of count entries and the serial of the [FVM_AVM1_FILE_BROWSE_LIST](../include/flashvm/avm1_file_reference.h#L17) request. Each entry supplies a host selection token and optional metadata. To cancel, pass null and zero. Context and list must stay live throughout event delivery.

The VM builds the whole Array before publishing fileList and calling onSelect. Invalid entries leave the previous result and request available. Cancellation keeps the previously published list and calls onCancel. Stale requests return [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). An invalid receiver, count or reentrant update within the host request returns [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47).

[C ABI](../include/flashvm/avm1_file_reference.h) · [Source / Исходник](../src/standard/file_reference_list.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_FILE_BROWSE_LIST` | macro / define | [include/flashvm/avm1_file_reference.h:17](../include/flashvm/avm1_file_reference.h#L17) |
| `fvm_avm1_file_list_select` | function | [include/flashvm/avm1_file_reference.h:113](../include/flashvm/avm1_file_reference.h#L113) |
| `FVM_AVM1FileSelection` | struct | [include/flashvm/avm1_file_reference.h:64](../include/flashvm/avm1_file_reference.h#L64) |
| `FVM_Context` | struct | [src/core/runtime.hpp:344](../src/core/runtime.hpp#L344) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:209](../src/core/runtime.hpp#L209) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
