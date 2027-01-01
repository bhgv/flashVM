# fvm_fre_context_dispatcher

**0.3100 · Export lifetime.** The host may pass a [dispatcher](FVM_FRE_CONTEXT_DISPATCHER.md) or an individual [named Function](FVM_FRE_CONTEXT_FUNCTION.md) through the existing [live function broker](REMOTE_FUNCTIONS.md). Transfer only the required authority. The dispatcher can reach the entire table. The callback runs on the broker thread with the original heap. FRE tokens and host pointers stay there. Reclaim the heap with `fvm_context_function_serve(owner, 0)` before reading status events or [disposing the context](FVM_FRE_CONTEXT_DISPOSE.md). Disposal removes the broker roots for that context. Calls to its stale proxies return [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) while the authority remains available. Closing the broker can instead cause a transport failure.

[Русский](FVM_FRE_CONTEXT_DISPATCHER.ru.md) · [FRE](FRE_ADAPTER.md) · [fre.h](../include/flashvm/fre.h) · [fre_call_binding.inc](../src/capi/fre_call_binding.inc)

~~~c
#include "flashvm/fre.h"
FVM_Result fvm_fre_context_dispatcher(FVM_FREContext *context, FVM_Object **out);
~~~

The returned Function takes a nonempty UTF-8 string of up to 1024 bytes with no embedded NUL, then ordinary FRE arguments. For example, dispatch("change", 2) passes one argument, 2. Matching is exact and case sensitive. An invalid key returns [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) and an unknown name returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). The callback and result follow the [single function](FVM_FRE_CONTEXT_FUNCTION.md) path. For event subscription use the [object](FVM_FRE_CONTEXT_OBJECT.md).

Link a C89 host with flashvm. Pass a live context and separate output out on the owner thread outside collection and callback execution. [FVM_OK](../include/flashvm/flashvm.h#L44) returns the same borrowed object each time. Different contexts have independent objects. A pin keeps the object alive through [context disposal](FVM_FRE_CONTEXT_DISPOSE.md). Calls retained by the guest return [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) after revocation. The host manages creation and disposal. Only give this object to guests authorized for the whole table.

Failure preserves out. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) indicates a missing pointer or busy or detached context. Allocation failure returns [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Lease creation and pin errors propagate. Tests cover [calls](../tests/fre_context.cpp) and [events](../tests/fre_status_avm2.cpp) on SWF 9 and AIR SWF 51 in both interpreter and JIT.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_function_serve` | function | [include/flashvm/capability.h:80](../include/flashvm/capability.h#L80) |
| `fvm_fre_context_dispatcher` | function | [include/flashvm/fre.h:208](../include/flashvm/fre.h#L208) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:52](../src/capi/fre_context_private.hpp#L52) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
