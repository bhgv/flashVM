# fvm_native_extension_unpublish

[Русский](FVM_NATIVE_EXTENSION_UNPUBLISH.ru.md) · [Extension object overview](NATIVE_EXTENSION_OBJECTS.md)

## Purpose

Remove a published extension name if its current own value still refers to the expected object. No guest callbacks run and no module is closed or lease revoked.

## Syntax

```c
#include "flashvm/native_module.h"
FVM_Result fvm_native_extension_unpublish(FVM_Context *context, const char *name,
    size_t length, FVM_Object *expected);
```

Owner thread only, outside collection/teardown. No network calls or guest execution. C89 header, link with flashvm. Local module-loader availability depends on the OS.

## Arguments and ownership

`context` is the live owning VM. `name` is a counted WTF-8 name; `length` excludes the terminator. `expected` must be a live object from that context. Pin it if no other root exists. The comparison prevents cleanup of one backend from removing a replacement.

## Result and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) removes the member, [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) if absent or replaced, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid owner/arguments, [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) if key preparation fails. Existing saved values remain live if rooted. Close or revoke separately, before destroying callback state.

## Example

```c
FVM_Result status = fvm_native_module_close(module);
if (status == FVM_OK) {
    status = fvm_native_extension_unpublish(context, "CAD", 3, cad);
}
```

[Complete CAD lifecycle](CAD_MODULE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_native_extension_unpublish` | function | [include/flashvm/native_module.h:231](../include/flashvm/native_module.h#L231) |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:252](../include/flashvm/native_module.h#L252) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
