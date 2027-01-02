# fvm_native_extension_publish

[Русский](FVM_NATIVE_EXTENSION_PUBLISH.ru.md) · [Extension object overview](NATIVE_EXTENSION_OBJECTS.md)

## Purpose

Publish an ordinary Object as an explicitly named extension under `Extensions` (AVM1) and `flashvm.Extensions` (AVM2). Create the ordinary namespace if absent.

## Syntax

```c
#include "flashvm/native_module.h"
FVM_Result fvm_native_extension_publish(FVM_Context *context, const char *name,
    size_t length, FVM_Object *object);
```

Owner thread only, outside collection/teardown. No network calls or guest execution. C89 header, link with flashvm. Local module-loader availability depends on the OS.

## Arguments and ownership

`context` is the live owner. `name` points to counted WTF-8 bytes, `length` is the byte count without a terminator. `object` is an ordinary Object from the same owner, e.g. from [`fvm_native_module_object`](../include/flashvm/native_module.h#L196) or [`fvm_native_extension_create`](../include/flashvm/native_module.h#L207). Numeric indices and the intrinsic prototype name are not admitted. No guest getter/setter is executed. Publication establishes a VM root through the namespace, not ownership of a module handle. A deliberate replacement changes the member value, not any saved Function or its lease.

## Result and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) publishes the entry. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid arguments, wrong owner/kind, reserved names, or an incompatible existing namespace. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) on allocation failure; a failed operation leaves previous entries unchanged. The ordinary namespace is visible to the owning guest and is not an authorization boundary.

## Example

```c
FVM_Result status = fvm_native_extension_publish(context, "CAD", 3, cad);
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
| `fvm_native_extension_create` | function | [include/flashvm/native_module.h:207](../include/flashvm/native_module.h#L207) |
| `fvm_native_extension_publish` | function | [include/flashvm/native_module.h:221](../include/flashvm/native_module.h#L221) |
| `fvm_native_module_object` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
