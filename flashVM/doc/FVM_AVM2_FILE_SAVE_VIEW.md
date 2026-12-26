# fvm_avm2_file_save_view

[Русский](FVM_AVM2_FILE_SAVE_VIEW.ru.md) · [FileReference.save](AVM2_FILE_REFERENCE_SAVE.md) · [Install a file host](FVM_AVM1_SET_FILE_HOST_EX.md)

## Syntax

```c
#include <flashvm/avm1_file_reference.h>
FVM_Result fvm_avm2_file_save_view(FVM_Context *context, FVM_Object *receiver,
    unsigned long serial, const unsigned char **data, size_t *count);
```

C89 additive ABI (implementation in C++98). No request or update structure changes.

| Parameter | Meaning |
|---|---|
| context | Live owning context, called on its owner thread during a SAVE callback. |
| receiver | Borrowed FileReference receiver of exactly that request. |
| serial | Nonzero request identity. |
| data | Required output receiving a borrowed read-only byte pointer. |
| count | Required output receiving exact number of bytes, not a string length. |

[FVM_OK](../include/flashvm/flashvm.h#L44) returns a snapshot, including null/zero for empty input. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers null arguments, zero serial, destruction or collection. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) covers a nonmatching receiver/serial, missing capability or calls outside the synchronous window. Provided outputs are cleared on failure. No blocking, allocation, script reentry or filesystem call.

Copy the snapshot before returning [FVM_OK](../include/flashvm/flashvm.h#L44) from the host callback. Do not retain the pointer; its lifetime ends even if the request is declined. Pin the receiver until completion or cancellation, and deliver events only after leaving the request callback. SAVE uses selection=0 and no URL; the name is just a suggested basename. The destination belongs to the host, not the VM. For SELECT, provide a nonzero host token (not retained as a future read grant), basename and exact snapshot length. OPEN must follow SELECT; PROGRESS total must match, received cannot regress. COMPLETE must report received=total=length. HTTP_ERROR is invalid. No automatic writing or browser required.

[Declaration](../include/flashvm/avm1_file_reference.h) · [Implementation](../src/standard/file_reference.cpp) · [Native host exercised by SWF](../tests/avm2_file_save.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_file_save_view` | function | [include/flashvm/avm1_file_reference.h:122](../include/flashvm/avm1_file_reference.h#L122) |
| `FVM_Context` | struct | [src/core/runtime.hpp:374](../src/core/runtime.hpp#L374) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:230](../src/core/runtime.hpp#L230) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
