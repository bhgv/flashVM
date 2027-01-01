# fvm_fre_extension_open

The [AIR factory](FVM_FRE_EXTENSION_PUBLISH.md) limits one registration to a copied ID of 1 through 1024 bytes and a positive host-selected count of live AS3 instances. At capacity creation returns null without entering the initializer. [Tests](../tests/fre_air.cpp) exercise rejection, release and slot reuse.

[fvm_fre_extension_open_ane](FVM_FRE_EXTENSION_OPEN_ANE.md) binds the verified ANE library pair to host callbacks.

[Русский](FVM_FRE_EXTENSION_OPEN.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Header](../include/flashvm/fre.h) · [Implementation](../src/capi/fre_context.cpp)

Bind callbacks supplied directly by the host to one live FlashVM owner.
The adapter supports source-level integration with trusted native code.
It performs no ANE discovery, file I/O, dynamic linking or binary compatibility
check. Reading an [ANE library](FVM_ANE_READ_LIBRARY.md) never opens an extension.

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_extension_open(FVM_Context *owner, FREInitializer initializer,
    FREFinalizer finalizer, FVM_FREExtension **out);
```

Link with `flashvm`. This host API is a source-level bridge for trusted
callbacks. The call runs synchronously on the owner thread with no thread
transfer, flags or cancellation.

Pass the live VM context in `owner` and an extension initializer in
`initializer`. It receives writable slots for native extensionData, the
required context initializer and an optional context finalizer. extensionData
can be NULL. The optional `finalizer` argument is the extension-wide callback
that releases extensionData after all instances have been disposed. It is
distinct from the context finalizer returned by the initializer.

Supply a non-null writable `out` slot. On [FVM_OK](../include/flashvm/flashvm.h#L44) the host owns the returned
opaque extension. Keep callback code and native state valid through explicit
[fvm_fre_extension_close](FVM_FRE_EXTENSION_CLOSE.md). Create each instance
with [fvm_fre_context_create](FVM_FRE_CONTEXT_CREATE.md). VM destruction
detaches the extension and skips native finalizers. The host still has to
dispose every instance and close the extension, in that order.

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers invalid host arguments or a busy owner.
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) means the initializer did not provide a context initializer.
[FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) reports an allocation failure. A callback exception gives
[FVM_ERROR](../include/flashvm/flashvm.h#L45). Failure preserves the previous output and yields no handle to close.
If opening fails after entering the initializer, the adapter calls the
supplied extension finalizer with the current extensionData. Make this
callback safe for partially initialized state, including NULL.

## Example

The extension has no native storage, so both finalizers are NULL.
The [context example](FVM_FRE_CONTEXT_CREATE.md) defines counter_init.
Combine the examples in one C source file and include the header above.
Pass the owner and the address of a fresh extension pointer to open_counter.

```c
void counter_init(void *, const uint8_t *, FREContext,
    uint32_t *, const FRENamedFunction **);

static void initialize(void **data, FREContextInitializer *init,
    FREContextFinalizer *finish)
{
    *data = NULL;
    *init = counter_init;
    *finish = NULL;
}

FVM_Result open_counter(FVM_Context *owner, FVM_FREExtension **extension)
{
    return fvm_fre_extension_open(owner, initialize, NULL, extension);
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
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_extension_close` | function | [include/flashvm/fre.h:128](../include/flashvm/fre.h#L128) |
| `fvm_fre_extension_open` | function | [include/flashvm/fre.h:63](../include/flashvm/fre.h#L63) |
| `fvm_fre_extension_open_ane` | function | [include/flashvm/fre.h:93](../include/flashvm/fre.h#L93) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
