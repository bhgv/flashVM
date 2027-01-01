# fvm_fre_context_create

**0.3111 · AIR 50/51.** For activation via `ExtensionContext.loadExtension(id, null)` the host can register a [verified ANE](FVM_FRE_EXTENSION_DEFER_ANE.md) or [FRE callbacks](FVM_FRE_EXTENSION_DEFER.md) ahead of time. Before activation createExtensionContext returns null and [fvm_fre_context_create](../include/flashvm/fre.h#L101) returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

[Русский](FVM_FRE_CONTEXT_CREATE.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Header](../include/flashvm/fre.h) · [Implementation](../src/capi/fre_context.cpp)

Initialize one extension instance and validate its complete function table
before exposing the handle to the host. A single open extension can have
multiple independent instances.

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_context_create(FVM_FREExtension *extension,
    const char *type, FVM_FREContext **out);
```

Link with `flashvm`. This host API is a source-level bridge for trusted
callbacks. The call runs synchronously on the owner thread with no thread
transfer, flags or cancellation.

Pass a live [extension](FVM_FRE_EXTENSION_OPEN.md) and a separate writable
`out` slot. The optional `type` is a NUL-terminated UTF-8 string of at most
1,024 bytes excluding the terminator. NULL passes no type. An empty string
passes a non-null pointer to the terminator. Keep the type readable through
the call. The context initializer receives extensionData, the type, an opaque
FREContext and writable count and table slots.
Use [FRESetContextNativeData](FRESETCONTEXTNATIVEDATA.md) inside the
initializer to associate native state with this instance.

The initializer may return zero functions. Otherwise supply a readable
FRENamedFunction array of exactly count entries, at most 4,096. Each entry
needs a non-null function and a unique nonempty NUL-terminated UTF-8 name
up to 1,024 bytes excluding the terminator. Keep the array and names valid
until creation returns. FlashVM copies names and callback registrations.
The host owns functionData and callback code and keeps them valid through
the context finalizer. Each functionData may be NULL.

[FVM_OK](../include/flashvm/flashvm.h#L44) returns an owned context. Access functions by
[counted name](FVM_FRE_CONTEXT_FUNCTION.md). Always
[dispose the context](FVM_FRE_CONTEXT_DISPOSE.md) before closing the extension,
including after owner teardown. No finalizer runs automatically at VM teardown.

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers invalid host arguments, an invalid type, a busy
extension or a detached owner. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) covers more than 4,096 entries,
a missing nonempty table, null callback, malformed name or duplicate name.
[FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) reports allocation failure, including std::bad_alloc in
the initializer. Other initializer exceptions give [FVM_ERROR](../include/flashvm/flashvm.h#L45). Failure
leaves out unchanged. If creation fails after entering
the context initializer, the adapter invokes the supplied context finalizer
to clean up partial state. A throwing finalizer changes the result to [FVM_ERROR](../include/flashvm/flashvm.h#L45).

## Example

The [open example](FVM_FRE_EXTENSION_OPEN.md) installs counter_init.
Its static table stays readable after the initializer returns. The callback
uses [FRENewObjectFromDouble](FRENEWOBJECTFROMDOUBLE.md) to return the argument
count or NULL on conversion failure. Call create_counter after a successful
open, passing the address of a fresh context pointer.

```c
static FREObject count_args(FREContext context, void *data,
    uint32_t argc, FREObject argv[])
{
    FREObject value;
    (void)context;
    (void)data;
    (void)argv;
    if (FRENewObjectFromDouble((double)argc, &value) != FRE_OK)
    {
        return NULL;
    }
    return value;
}

void counter_init(void *data, const uint8_t *type, FREContext context,
    uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction functions[] = {
        {(const uint8_t *)"count", NULL, count_args}
    };
    (void)data;
    (void)type;
    (void)context;
    *count = 1;
    *table = functions;
}

FVM_Result create_counter(FVM_FREExtension *extension, FVM_FREContext **context)
{
    return fvm_fre_context_create(extension, NULL, context);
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
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:53](../src/capi/fre_context_private.hpp#L53) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
