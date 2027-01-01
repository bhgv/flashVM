# fvm_fre_context_dispose

**0.3112 · ExtensionContext.call.** On an AS3-created instance, an unknown function name or a malformed key, including an embedded zero, raises ArgumentError. A call after dispose raises Error, as does an invalid native result token. These exceptions have errorID 0. The private marker belongs to the function, so a saved reference follows the same rule after collection and even when invoked with a different receiver. No pointer to a disposed context is retained. The [AVM2 adapter](../src/avm2/native_lease_call.cpp) passes through allocation errors, unsupported data and execution limits. Host-created proxies and calls through [fvm_function_invoke](../include/flashvm/function.h#L79) retain the C contract. [Regression](../tests/fre_air.cpp) covers SWF 44, 50 and 51 in both modes.

**0.3100 · Export lifetime.** The host may pass a [dispatcher](FVM_FRE_CONTEXT_DISPATCHER.md) or an individual [named Function](FVM_FRE_CONTEXT_FUNCTION.md) through the existing [live function broker](REMOTE_FUNCTIONS.md). Transfer only the required authority. The dispatcher can reach the entire table. The callback runs on the broker thread with the original heap. FRE tokens and host pointers stay there. Reclaim the heap with `fvm_context_function_serve(owner, 0)` before reading status events or [disposing the context](FVM_FRE_CONTEXT_DISPOSE.md). Disposal removes the broker roots for that context. Calls to its stale proxies return [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) while the authority remains available. Closing the broker can instead cause a transport failure.

[Русский](FVM_FRE_CONTEXT_DISPOSE.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Header](../include/flashvm/fre.h) · [Implementation](../src/capi/fre_context.cpp)

Retire one [context](FVM_FRE_CONTEXT_CREATE.md) once all calls through it
have unwound. The operation revokes every issued Function before invoking
the optional context finalizer.

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_context_dispose(FVM_FREContext *context);
```

Link with `flashvm`. This host API is a source-level bridge for trusted
callbacks. The call runs synchronously on the owner thread with no thread
transfer, flags or cancellation.

Pass the non-null host-owned handle `context`. During finalization the
context's native data remains accessible through
[FREGetContextNativeData](FREGETCONTEXTNATIVEDATA.md). Keep callback code,
functionData and native resources alive through this call. Independently
rooted [Functions](FVM_FRE_CONTEXT_FUNCTION.md) lose access to the native
code even if the VM still retains them. Direct invocation after revocation
returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers a null handle or busy state, including active
callbacks. A busy rejection preserves the live handle. Retry on the owner
thread when those calls have returned. [FVM_OK](../include/flashvm/flashvm.h#L44) consumes the handle. [FVM_ERROR](../include/flashvm/flashvm.h#L45)
from a throwing finalizer **also consumes the handle**. Do not retry or use
the consumed pointer. The host must dispose every context before
[closing the extension](FVM_FRE_EXTENSION_CLOSE.md).

If VM destruction has already detached the owner, disposal is still required.
Teardown runs no native finalizers. Only the host handle can be used for
cleanup at that point. VM object pointers have already expired.

## Example

Pass the address of a valid context handle. Clear it on either consuming
result. If the callback is still running, retain the pointer and defer
cleanup until it returns.

```c
FVM_Result dispose_counter(FVM_FREContext **context)
{
    FVM_Result status = fvm_fre_context_dispose(*context);
    if (status == FVM_OK || status == FVM_ERROR)
    {
        *context = NULL;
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
| `fvm_context_function_serve` | function | [include/flashvm/capability.h:80](../include/flashvm/capability.h#L80) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fre_context_dispose` | function | [include/flashvm/fre.h:121](../include/flashvm/fre.h#L121) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:58](../src/capi/fre_context_private.hpp#L58) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
