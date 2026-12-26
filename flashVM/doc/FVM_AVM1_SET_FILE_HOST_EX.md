# fvm_avm1_set_file_host_ex

[Русский](FVM_AVM1_SET_FILE_HOST_EX.ru.md) · [Local file loading](AVM2_SWF10_FILE_LOAD.md) · [Legacy setter](FVM_AVM1_SET_FILE_HOST.md)

## Syntax

```c
#include <flashvm/avm1_file_reference.h>
FVM_Result fvm_avm1_set_file_host_ex(FVM_Context *context,
    FVM_AVM1FileHost callback, void *userdata, unsigned int capabilities);
```

Install an optional file chooser and transfer handler on a live context. This is additive C89 FlashVM ABI, implemented in C++98. It preserves the layout of the existing request and update structs.

| Parameter | Meaning |
|---|---|
| `context` | Live context, called on its owner thread. |
| `callback` | Borrowed file request handler; null disables it. |
| `userdata` | Borrowed opaque pointer passed to callback; null when disabling. |
| `capabilities` | Zero for old behavior; [`FVM_AVM1_FILE_CAP_LOAD`](../include/flashvm/avm1_file_reference.h#L23) enables [`FVM_AVM1_FILE_LOAD`](../include/flashvm/avm1_file_reference.h#L18) and byte completion. [FVM_AVM1_FILE_CAP_SAVE](../include/flashvm/avm1_file_reference.h#L22) enables SAVE and [snapshot view](FVM_AVM2_FILE_SAVE_VIEW.md). Combine the two flags freely; no unknown flags allowed; zero when disabling. |

## Result and ownership

[`FVM_OK`](../include/flashvm/flashvm.h#L44) replaces the binding and invalidates all prior selection tokens and serials. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects a null/unavailable context, active request callback, GC/destruction, unknown capability or inconsistent null binding. Failure does not replace the binding. The VM does not release the former host's pending I/O, pins or grants; the former host cancels and cleans up those resources. Do not retain borrowed request-view pointers. Pin the receiver until delivery or cancellation, and deliver later on the owner thread. No callback or I/O is performed by the setter itself.

The legacy [`fvm_avm1_set_file_host`](../include/flashvm/avm1_file_reference.h#L96) is equivalent to zero capabilities. A host providing local load must authorize source + token, retain the approved file and report completion via [fvm_avm2_file_load_complete](FVM_AVM2_FILE_LOAD_COMPLETE.md). See the [runnable host example](../tests/avm2_file_load.inc) and [AS3 tutorial](../examples/actionscript/swf10_file_load/README.md).

For local saving, authorize the source and user-selected destination, copy the snapshot during SAVE and report events after the callback returns. [AS3 save tutorial](../examples/actionscript/swf10_file_save/README.md).

[Declaration](../include/flashvm/avm1_file_reference.h) · [Implementation](../src/standard/file_reference.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_FILE_CAP_LOAD` | macro / define | [include/flashvm/avm1_file_reference.h:23](../include/flashvm/avm1_file_reference.h#L23) |
| `FVM_AVM1_FILE_CAP_SAVE` | macro / define | [include/flashvm/avm1_file_reference.h:22](../include/flashvm/avm1_file_reference.h#L22) |
| `FVM_AVM1_FILE_LOAD` | macro / define | [include/flashvm/avm1_file_reference.h:18](../include/flashvm/avm1_file_reference.h#L18) |
| `fvm_avm1_set_file_host` | function | [include/flashvm/avm1_file_reference.h:96](../include/flashvm/avm1_file_reference.h#L96) |
| `fvm_avm1_set_file_host_ex` | function | [include/flashvm/avm1_file_reference.h:107](../include/flashvm/avm1_file_reference.h#L107) |
| `FVM_AVM1FileHost` | callback typedef | [include/flashvm/avm1_file_reference.h:89](../include/flashvm/avm1_file_reference.h#L89) |
| `fvm_avm2_file_load_complete` | function | [include/flashvm/avm1_file_reference.h:136](../include/flashvm/avm1_file_reference.h#L136) |
| `FVM_Context` | struct | [src/core/runtime.hpp:374](../src/core/runtime.hpp#L374) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
