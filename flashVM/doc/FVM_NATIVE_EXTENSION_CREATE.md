# fvm_native_extension_create

[Русский](FVM_NATIVE_EXTENSION_CREATE.ru.md) · [Extension object overview](NATIVE_EXTENSION_OBJECTS.md)

## Purpose

Create a fresh ordinary Object recognized by AVM1 and AVM2 without a local DSO. Use for linked native callbacks or remote proxy methods.

## Syntax

```c
#include "flashvm/native_module.h"
FVM_Result fvm_native_extension_create(FVM_Context *context, FVM_Object **out);
```

Owner thread only, outside collection/teardown. No network calls or guest execution. C89 header, link with flashvm. Local module-loader availability depends on the OS.

## Arguments and ownership

`context` is the live owner; `out` is a writable output slot. Root the returned object before GC. This function allocates no module state or leases; use [`fvm_native_lease_create`](../include/flashvm/native_lease.h#L38) and [`fvm_object_set`](../include/flashvm/value.h#L106) to attach callable members. The host owns the callbacks and their independent state.

## Result and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) creates an Object; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid arguments or an unavailable owner; [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) on allocation failure. On error the output is unchanged. No native code is loaded.

## Example

```c
FVM_Object *service = 0;
FVM_Result status = fvm_native_extension_create(context, &service);
if (status == FVM_OK) {
    status = fvm_native_extension_publish(context, "Service", 7, service);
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
| `fvm_native_extension_create` | function | [include/flashvm/native_module.h:207](../include/flashvm/native_module.h#L207) |
| `fvm_native_extension_publish` | function | [include/flashvm/native_module.h:221](../include/flashvm/native_module.h#L221) |
| `fvm_native_lease_create` | function | [include/flashvm/native_lease.h:38](../include/flashvm/native_lease.h#L38) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `fvm_object_set` | function | [include/flashvm/value.h:106](../include/flashvm/value.h#L106) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
