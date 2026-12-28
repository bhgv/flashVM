# fvm_graphics_program_bind

[Русский](FVM_GRAPHICS_PROGRAM_BIND.ru.md) · [Programs](GRAPHICS_PROGRAM.md) · [Tutorial](../examples/embedding/graphics_program/README.md)

## Syntax

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_bind(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);
```

Select an uploaded, live program on the device owner thread. The two
fields of `handle` must identify a program owned by `device`; an all-zero
handle removes the selection. Empty programs and foreign, raw, stale or
partially zero handles are rejected with [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). The old
selection survives rejection. A lost device returns [`FVM_ERROR`](../include/flashvm/flashvm.h#L45).
The binding is a weak native token: disposing the program or losing the
context clears it. Reupload updates the selected plan, not the token.
No provider callbacks are performed and no surface is needed.

See also: [fvm_graphics_program_get_bound](FVM_GRAPHICS_PROGRAM_GET_BOUND.md) · [fvm_graphics_program_set_constants](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.md) · [fvm_graphics_program_run_bound](FVM_GRAPHICS_PROGRAM_RUN_BOUND.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_bind` | function | [include/flashvm/graphics_program.h:130](../include/flashvm/graphics_program.h#L130) |
| `fvm_graphics_program_get_bound` | function | [include/flashvm/graphics_program.h:136](../include/flashvm/graphics_program.h#L136) |
| `fvm_graphics_program_run_bound` | function | [include/flashvm/graphics_program.h:160](../include/flashvm/graphics_program.h#L160) |
| `fvm_graphics_program_set_constants` | function | [include/flashvm/graphics_program.h:149](../include/flashvm/graphics_program.h#L149) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
