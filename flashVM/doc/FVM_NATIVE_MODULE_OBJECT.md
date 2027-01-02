# fvm_native_module_object

[Русский](FVM_NATIVE_MODULE_OBJECT.ru.md) · [Extension object overview](NATIVE_EXTENSION_OBJECTS.md)

## Purpose

Build a private Object containing all exports of an open trusted V1 or V2 module. No globals, loading or guest calls run.

## Syntax

```c
#include "flashvm/native_module.h"
FVM_Result fvm_native_module_object(FVM_NativeModule *module, FVM_Object **out);
```

Owner thread only, outside collection/teardown. No network calls or guest execution. C89 header, link with flashvm. Local module-loader availability depends on the OS.

## Arguments and ownership

`module` is a live admitted host-owned handle. `out` is a writable result slot; remains unchanged on failure. The returned Object is borrowed from the owner VM. Pin it or place it in a rooted object before GC. Each export is an own Function with a tracked lease. Multiple calls on one handle share its native state; separate opens are independent.

## Result and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) returns the complete Object; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid, detached or busy handles, malformed or duplicate names (current property casing), numeric indices or `__proto__`. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) on allocation failure, other validation errors as returned by the property key decoder. Any partial leases are revoked and earlier registrations survive. Close explicitly with [`fvm_native_module_close`](../include/flashvm/native_module.h#L252) (including after owner detach).

## Example

```c
FVM_Object *cad = 0;
FVM_Result status = fvm_native_module_object(module, &cad);
if (status == FVM_OK) {
    status = fvm_native_extension_publish(context, "CAD", 3, cad);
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
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_native_extension_publish` | function | [include/flashvm/native_module.h:221](../include/flashvm/native_module.h#L221) |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:252](../include/flashvm/native_module.h#L252) |
| `fvm_native_module_object` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `FVM_NativeModule` | struct | [src/capi/native_module.cpp:26](../src/capi/native_module.cpp#L26) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
