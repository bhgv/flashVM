# fvm_fre_extension_status_pending

[Русский](FVM_FRE_EXTENSION_STATUS_PENDING.ru.md) · [Wake registration](FVM_FRE_EXTENSION_STATUS_NOTIFY.md) · [FRE adapter](FRE_ADAPTER.md)

Read the total number of queued status records across all live instances
of a registered extension, including manual and AS3-created instances.

```c
#include "flashvm/fre.h"
FVM_Result fvm_fre_extension_status_pending(FVM_FREExtension *extension, size_t *pending);
```

Link with flashvm. On the idle owner thread supply an open, attached
`extension` and writable `pending`. [FVM_OK](../include/flashvm/flashvm.h#L44) stores the count in records (zero
if empty). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) leaves the output unchanged, including on
null arguments, a busy or detached extension, and calls during collection
or a native callback. No event is consumed or delivered and no memory is
allocated. The count is read under the status registry mutex in constant time.
A new post can change it immediately after return, so use the paired wake
and a lost-wake-safe native wait handshake instead of interval polling.

Each accepted post increments the count before signalling; each poll,
dispatch (even if a listener raises an error), context rollback or disposal
removes its consumed or discarded records. Existing per-instance limits
and FIFO order are unchanged.

```c
size_t queued = 0;
FVM_Result status = fvm_fre_extension_status_pending(extension, &queued);
if (status == FVM_OK && queued != 0)
{
    /* Service the appropriate context on the owner, then recheck. */
}
```

[Declaration](../include/flashvm/fre.h) · [Implementation](../src/capi/fre_status.cpp)
· [Regression](../tests/fre_status.cpp) · [Guest instances](../tests/fre_air.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fre_extension_status_pending` | function | [include/flashvm/fre.h:203](../include/flashvm/fre.h#L203) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
