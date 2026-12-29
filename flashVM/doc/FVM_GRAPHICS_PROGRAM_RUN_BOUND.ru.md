# fvm_graphics_program_run_bound

[English](FVM_GRAPHICS_PROGRAM_RUN_BOUND.md) · [Программы](GRAPHICS_PROGRAM.ru.md) · [Учебный пример](../examples/embedding/graphics_program/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_run_bound(FVM_GraphicsDevice *device, FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs *inputs, FVM_GraphicsShaderOutputs *out);
```

Вычисляет один вызов выбранной программы с банком контекста.
Размеры структур inputs и out должны точно соответствовать ABI.
Для вершины копируются `inputs->attributes`, для фрагмента —
`inputs->varyings`. Константы вызывающего игнорируются, используются
текущие константы соответствующего банка устройства. Вычислитель
записывает `out` только при успехе. Без привязки — [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49),
потеря устройства — [`FVM_ERROR`](../include/flashvm/flashvm.h#L45), неверные структуры, этап или арифметика —
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Как и вычислитель с явным токеном, это CPU-эталон,
а не рисование: нет интерполяции, изменения буфера или GPU-вызова; [tex](GRAPHICS_AGAL_TEXTURE.ru.md) использует текущие привязки текстур.

См. также: [fvm_graphics_program_bind](FVM_GRAPHICS_PROGRAM_BIND.ru.md) · [fvm_graphics_program_get_bound](FVM_GRAPHICS_PROGRAM_GET_BOUND.ru.md) · [fvm_graphics_program_set_constants](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.ru.md).

С 0.2804 прежний ABI отклоняет возможные чтения/записи v8/v9 до вызова. Для таких планов используйте [полный интерфейс](FVM_GRAPHICS_PROGRAM_RUN_BOUND2.ru.md). Выбранные банки заимствуются на время синхронного вызова потока владельца.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_bind` | function | [include/flashvm/graphics_program.h:160](../include/flashvm/graphics_program.h#L160) |
| `fvm_graphics_program_get_bound` | function | [include/flashvm/graphics_program.h:166](../include/flashvm/graphics_program.h#L166) |
| `fvm_graphics_program_run_bound` | function | [include/flashvm/graphics_program.h:201](../include/flashvm/graphics_program.h#L201) |
| `fvm_graphics_program_set_constants` | function | [include/flashvm/graphics_program.h:179](../include/flashvm/graphics_program.h#L179) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsShaderInputs` | struct | [include/flashvm/graphics_program.h:34](../include/flashvm/graphics_program.h#L34) |
| `FVM_GraphicsShaderOutputs` | struct | [include/flashvm/graphics_program.h:45](../include/flashvm/graphics_program.h#L45) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
