# fvm_graphics_program_set_constants

[English](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.md) · [Программы](GRAPHICS_PROGRAM.ru.md) · [Учебный пример](../examples/embedding/graphics_program/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_set_constants(FVM_GraphicsDevice *device, FVM_GraphicsShaderStage stage, unsigned int first, unsigned int count, const float *values, size_t value_count);
```

Копирует `count` последовательных регистров float4 из `values` в
выбранный банк устройства, начиная с регистра `first` (с нуля).
Вершинный банк: 128 регистров, фрагментный: 28. `value_count` — количество
float, не байты, ровно четыре на регистр. При нулевой записи до конца
банка включительно допустим NULL. Все компоненты должны быть конечными.
Весь диапазон и все компоненты проверяются до записи. Неверный этап,
диапазон, размер, null для непустой записи или неконечное значение
дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47), потеря — [`FVM_ERROR`](../include/flashvm/flashvm.h#L45). Банки изначально
нулевые, сохраняются при привязке, повторной загрузке и смене поверхности,
сбрасываются при потере контекста. Поверхность, выбранная программа
и callback провайдера не нужны. Вызов только из потока владельца.

См. также: [fvm_graphics_program_bind](FVM_GRAPHICS_PROGRAM_BIND.ru.md) · [fvm_graphics_program_get_bound](FVM_GRAPHICS_PROGRAM_GET_BOUND.ru.md) · [fvm_graphics_program_run_bound](FVM_GRAPHICS_PROGRAM_RUN_BOUND.ru.md).

0.2799: [Расширенный банк fc AGAL2](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS_OPTIONS.ru.md).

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
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
