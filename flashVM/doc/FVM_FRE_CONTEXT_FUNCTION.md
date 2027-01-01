# fvm_fre_context_function

[fvm_fre_context_object](FVM_FRE_CONTEXT_OBJECT.md) · [fvm_fre_context_dispatcher](FVM_FRE_CONTEXT_DISPATCHER.md)

[Русский](FVM_FRE_CONTEXT_FUNCTION.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Header](../include/flashvm/fre.h) · [Implementation](../src/capi/fre_context.cpp)

Look up a named context entry and obtain a first-class FlashVM Function
that can be passed directly to a caller without publishing a global name.

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_context_function(FVM_FREContext *context,
    const char *name, size_t length, FVM_Object **out);
```

Link with `flashvm`. This host API is a source-level bridge for trusted
callbacks. The call runs synchronously on the owner thread with no thread
transfer, flags or cancellation.

Pass a live [context](FVM_FRE_CONTEXT_CREATE.md), an exact UTF-8 `name`
and its `length` of 1–1,024 bytes. Match case and exclude every NUL byte,
including the terminator. The counted bytes need only remain readable
during lookup. Supply a separate writable `out` slot.

The first successful lookup creates a private
[native lease](FVM_NATIVE_LEASE_CREATE.md) and pins its Function.
Subsequent lookups of the same name on that context return the same
object. Lookup does not invoke the native callback. [FVM_OK](../include/flashvm/flashvm.h#L44) writes a
borrowed pointer, owned by the VM. Never free it or drop the adapter's pin.
To retain it across [disposal](FVM_FRE_CONTEXT_DISPOSE.md), acquire your own
[fvm_gc_pin](../include/flashvm/gc.h#L60) before disposal and pair it with
[fvm_gc_unpin](../include/flashvm/gc.h#L70) before VM teardown. The extra pin preserves the object only.
After revocation, direct invocation returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). No VM object
pointer survives owner destruction.

[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) means that no entry has the requested name.
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers invalid host arguments, busy state or a
detached owner. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) reports allocation failure. Failure
leaves out unchanged. Invocation is a separate operation with its own status.

## Example

Use the [counter context](FVM_FRE_CONTEXT_CREATE.md), its live VM owner and
a writable result slot. The five bytes of count select the callback.
[fvm_function_invoke](../include/flashvm/function.h#L79) supplies two numeric
arguments, so the callback returns the Number 2 on success. Dispose the
context even if lookup or invocation fails.

```c
#include "flashvm/function.h"

FVM_Result call_counter(FVM_Context *owner, FVM_FREContext *context,
    FVM_Value *result)
{
    FVM_Object *fn;
    FVM_Value args[2];
    FVM_Result status = fvm_fre_context_function(context, "count", 5, &fn);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_value_number(&args[0], 10);
    fvm_value_number(&args[1], 20);
    return fvm_function_invoke(owner, fn, NULL, 2, args, result);
}
```

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_fre_context_dispatcher` | function | [include/flashvm/fre.h:208](../include/flashvm/fre.h#L208) |
| `fvm_fre_context_function` | function | [include/flashvm/fre.h:111](../include/flashvm/fre.h#L111) |
| `fvm_fre_context_object` | function | [include/flashvm/fre.h:217](../include/flashvm/fre.h#L217) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:58](../src/capi/fre_context_private.hpp#L58) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../include/flashvm/gc.h#L60) |
| `fvm_gc_unpin` | function | [include/flashvm/gc.h:70](../include/flashvm/gc.h#L70) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../include/flashvm/value.h#L50) |
<!-- source-links:end -->
