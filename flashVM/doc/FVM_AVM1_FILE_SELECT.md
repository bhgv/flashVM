# fvm_avm1_file_select

[Русский](FVM_AVM1_FILE_SELECT.ru.md) · [AVM1](AVM1_HOST_SERVICES.md)

```c
FVM_Result fvm_avm1_file_select(FVM_Context *context, FVM_Object *file, unsigned long serial, const FVM_AVM1FileSelection *entry);
```

Deliver a file selection with optional creation and modification dates and a native creator code. The receiver is a pinned FileReference from this context. Pass the nonzero serial and a borrowed entry after the chooser callback has returned. Both dates are UTC milliseconds since 1970 and are read only when their flags are present. The host token identifies the file on subsequent upload requests.

Return [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for a stale serial or [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for an invalid receiver or entry. An accepted selection updates the metadata before onSelect. The host retains its token and releases the VM pin when it no longer needs to send events.

[C ABI](../include/flashvm/avm1_file_reference.h) · [Source / Исходник](../src/standard/file_reference.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_file_select` | function | [include/flashvm/avm1_file_reference.h:104](../include/flashvm/avm1_file_reference.h#L104) |
| `FVM_AVM1FileSelection` | struct | [include/flashvm/avm1_file_reference.h:64](../include/flashvm/avm1_file_reference.h#L64) |
| `FVM_Context` | struct | [src/core/runtime.hpp:343](../src/core/runtime.hpp#L343) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:208](../src/core/runtime.hpp#L208) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
