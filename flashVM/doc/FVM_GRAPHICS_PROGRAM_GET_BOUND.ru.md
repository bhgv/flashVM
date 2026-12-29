# fvm_graphics_program_get_bound

[English](FVM_GRAPHICS_PROGRAM_GET_BOUND.md) · [Программы](GRAPHICS_PROGRAM.ru.md) · [Учебный пример](../examples/embedding/graphics_program/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_get_bound(FVM_GraphicsDevice *device, FVM_GraphicsHandle *out);
```

При успехе записывает токен выбранной программы своего устройства в
`out`, не передавая владение и не создавая GC-корень. Если нет выбранной
программы — [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Null-аргумент даёт [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47),
потерянное устройство — [`FVM_ERROR`](../include/flashvm/flashvm.h#L45). При ошибке `out` неизменен.
Токен допустим, пока у вызывающего живы контекст и программа.

См. также: [fvm_graphics_program_bind](FVM_GRAPHICS_PROGRAM_BIND.ru.md) · [fvm_graphics_program_set_constants](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.ru.md) · [fvm_graphics_program_run_bound](FVM_GRAPHICS_PROGRAM_RUN_BOUND.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_bind` | function | [include/flashvm/graphics_program.h:138](../include/flashvm/graphics_program.h#L138) |
| `fvm_graphics_program_get_bound` | function | [include/flashvm/graphics_program.h:144](../include/flashvm/graphics_program.h#L144) |
| `fvm_graphics_program_run_bound` | function | [include/flashvm/graphics_program.h:179](../include/flashvm/graphics_program.h#L179) |
| `fvm_graphics_program_set_constants` | function | [include/flashvm/graphics_program.h:157](../include/flashvm/graphics_program.h#L157) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
