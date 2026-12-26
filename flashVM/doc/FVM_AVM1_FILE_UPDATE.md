# fvm_avm1_file_update

[Русский](FVM_AVM1_FILE_UPDATE.ru.md) · [AVM1](AVM1_HOST_SERVICES.md)

```c
FVM_Result fvm_avm1_file_update(FVM_Context *context, FVM_Object *file, unsigned long serial, const FVM_AVM1FileUpdate *update);
```

Deliver a chooser or transfer event on the owner thread after the request callback returns. Pass the pinned FileReference object, its nonzero serial and a borrowed event view. The chooser reports a user-authorized opaque token and basename with SELECTED. Use OPENED, PROGRESS and COMPLETED for transfers. Report HTTP_ERROR, IO_ERROR, DENIED or CANCELLED to terminate unsuccessful requests. Terminal events may run a listener that starts another operation.

Returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for stale serials and [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid event data or delivery inside the host sink. Otherwise the result reflects event delivery. The host releases its pin when the transfer no longer needs it.

[C ABI](../include/flashvm/avm1_file_reference.h) · [Source / Исходник](../src/standard/file_reference.cpp)

For LOAD, progress supplies the exact selected size. Byte-less COMPLETED and HTTP_ERROR are rejected; use [fvm_avm2_file_load_complete](FVM_AVM2_FILE_LOAD_COMPLETE.md) for success, IO_ERROR or DENIED for failure.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_file_update` | function | [include/flashvm/avm1_file_reference.h:144](../include/flashvm/avm1_file_reference.h#L144) |
| `FVM_AVM1FileUpdate` | struct | [include/flashvm/avm1_file_reference.h:56](../include/flashvm/avm1_file_reference.h#L56) |
| `fvm_avm2_file_load_complete` | function | [include/flashvm/avm1_file_reference.h:136](../include/flashvm/avm1_file_reference.h#L136) |
| `FVM_Context` | struct | [src/core/runtime.hpp:374](../src/core/runtime.hpp#L374) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:230](../src/core/runtime.hpp#L230) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
