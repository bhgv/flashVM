# fvm_graphics_program_dispose

[Русский](FVM_GRAPHICS_PROGRAM_DISPOSE.ru.md) · [AGAL](GRAPHICS_PROGRAM.md) · [Tutorial](../examples/embedding/graphics_program/README.md)

## Syntax

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);
```

Release a program resource and return its logical bytes and slot to the device.

- `device`: live owner-thread device.
- `handle`: same-device program token.

[FVM_OK](../include/flashvm/flashvm.h#L44) releases and invalidates the token; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects foreign, expired, lost or non-program tokens. No provider buffer callback; no allocation. Subsequent use fails even after restore. Destroying or losing the device releases undisposed programs.

Owner thread only; synchronous, no transfer of device ownership. Native C API since v0.2690; not tied to a SWF version.

## Example

```c
fvm_graphics_program_dispose(device, program);
```

The complete tutorial checks return status and destroys the device.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_dispose` | function | [include/flashvm/graphics_program.h:150](../include/flashvm/graphics_program.h#L150) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
