# fvm_avm2_file_load_complete

[Русский](FVM_AVM2_FILE_LOAD_COMPLETE.ru.md) · [Local file loading](AVM2_SWF10_FILE_LOAD.md) · [Host installation](FVM_AVM1_SET_FILE_HOST_EX.md)

## Syntax

```c
#include <flashvm/avm1_file_reference.h>
FVM_Result fvm_avm2_file_load_complete(FVM_Context *context,
    FVM_Object *receiver, unsigned long serial,
    const unsigned char *data, size_t count);
```

Complete a pending local `FileReference.load()` using copied binary data. Available through the C89 FlashVM library after explicit host opt-in, independent of the interpreter/JIT choice.

| Parameter | Meaning |
|---|---|
| `context` | Live context, on its owner thread. |
| `receiver` | Pinned same-context AS3 FileReference that initiated LOAD. |
| `serial` | Nonzero original request ID, from the current host binding. |
| `data` | Borrowed pointer to readable binary bytes, null only if count is zero. |
| `count` | Number of bytes, equal to selected metadata size and at least the last reported progress. |

## Return values and side effects

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): copies bytes into a fresh managed ByteArray, sets data and retires the serial before invoking COMPLETE. A listener may initiate another operation synchronously; do not assume the previous serial is still pending.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49): stale serial or host generation, no callback or data publication.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): wrong receiver, null argument, zero serial, wrong operation, unsupported host, synchronous delivery from inside the request, GC/destruction or inconsistent size. No new data is published.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) or execution-work failure: size/allocation/budget failed before publication. The host may report an I/O failure to close a still-pending serial.
- A listener error can be propagated after data publication and retirement. Do not retry completion without checking the serial.

The buffer is copied; host storage may be released after return. The host pins the receiver and releases that pin when completion/cancellation is settled. Do not call concurrently on the same VM context or from an I/O worker. Marshal the data through an owner-thread queue first. Do not deliver a legacy COMPLETED update for LOAD; it would lack the bytes and is rejected. Deliver IO_ERROR or DENIED with [fvm_avm1_file_update](FVM_AVM1_FILE_UPDATE.md) when a permitted read fails or is revoked.

See the [test host](../tests/avm2_file_load.inc), [declaration](../include/flashvm/avm1_file_reference.h) and [implementation](../src/avm2/library_files.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_file_update` | function | [include/flashvm/avm1_file_reference.h:144](../include/flashvm/avm1_file_reference.h#L144) |
| `fvm_avm2_file_load_complete` | function | [include/flashvm/avm1_file_reference.h:136](../include/flashvm/avm1_file_reference.h#L136) |
| `FVM_Context` | struct | [src/core/runtime.hpp:374](../src/core/runtime.hpp#L374) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:230](../src/core/runtime.hpp#L230) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
