# fvm_fre_extension_close

**0.3111 · AIR 50/51.** For activation via `ExtensionContext.loadExtension(id, null)` the host can register a [verified ANE](FVM_FRE_EXTENSION_DEFER_ANE.md) or [FRE callbacks](FVM_FRE_EXTENSION_DEFER.md) ahead of time. Before activation createExtensionContext returns null and [fvm_fre_context_create](../include/flashvm/fre.h#L101) returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

The [AIR factory](FVM_FRE_EXTENSION_PUBLISH.md) limits one registration to a copied ID of 1 through 1024 bytes and a positive host-selected count of live AS3 instances. At capacity creation returns null without entering the initializer. [Tests](../tests/fre_air.cpp) exercise rejection, release and slot reuse.

[Русский](FVM_FRE_EXTENSION_CLOSE.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Header](../include/flashvm/fre.h) · [Implementation](../src/capi/fre_context.cpp)

Finish one [extension](FVM_FRE_EXTENSION_OPEN.md) after explicitly
[disposing](FVM_FRE_CONTEXT_DISPOSE.md) all its host-created contexts. The adapter
calls the optional extension finalizer with the original extensionData.

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_extension_close(FVM_FREExtension *extension);
```

Link with `flashvm`. This host API is a source-level bridge for trusted
callbacks. The call runs synchronously on the owner thread with no thread
transfer, flags or cancellation.

Pass the non-null host-owned `extension` handle. Keep native code and
extensionData alive until this operation finishes. A successful close
consumes the handle even if no finalizer was supplied. The host manages
the lifetime of any separately loaded native library.

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers a null handle, busy state or any remaining
host-created context. A rejected close preserves the live handle. Wait for in-flight
callbacks to return, dispose all contexts and retry on the owner thread.
[FVM_OK](../include/flashvm/flashvm.h#L44) consumes the extension. [FVM_ERROR](../include/flashvm/flashvm.h#L45) from a throwing finalizer **also
consumes it**. Never reuse that pointer or invoke the finalizer twice.

VM teardown detaches the owner without running native finalizers. Each
host-created context and the extension still require explicit cleanup, in that order,
even if the VM is gone. A detached handle cannot be used to create more
contexts.

## Example

Pass the address of the extension handle used by the counter example.
Call this helper even if creation of a context failed after a successful
open. For a live instance, dispose_counter must first consume the context.
A rejected close keeps the pointer available for a later attempt.

```c
FVM_Result close_counter(FVM_FREExtension **extension)
{
    FVM_Result status = fvm_fre_extension_close(*extension);
    if (status == FVM_OK || status == FVM_ERROR)
    {
        *extension = NULL;
    }
    return status;
}
```

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_extension_close` | function | [include/flashvm/fre.h:128](../include/flashvm/fre.h#L128) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
