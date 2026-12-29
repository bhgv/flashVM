# fvm_graphics_program_create

[Русский](FVM_GRAPHICS_PROGRAM_CREATE.ru.md) · [AGAL](GRAPHICS_PROGRAM.md) · [Tutorial](../examples/embedding/graphics_program/README.md)

## Syntax

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_create(FVM_GraphicsDevice *device, FVM_GraphicsHandle *out);
```

Create an empty retained AGAL1 pair; no shader is ready yet.

- `device`: live owner-thread device, not lost.
- `out`: writable handle, unchanged on failure.

Returns [FVM_OK](../include/flashvm/flashvm.h#L44) with a new token; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for null parameters; [FVM_ERROR](../include/flashvm/flashvm.h#L45) for a lost device; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for slot/byte exhaustion or allocation failure; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) on exhausted token space. The program header is charged immediately; upload charges the exact decoded arrays since 0.2802. No provider callback or configured surface.

Owner thread only; synchronous, no transfer of device ownership. Native C API since v0.2690; not tied to a SWF version.

## Example

```c
fvm_graphics_program_create(device, &program);
```

The complete tutorial checks return status and destroys the device.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_create` | function | [include/flashvm/graphics_program.h:58](../include/flashvm/graphics_program.h#L58) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
