# fvm_graphics_program_set_constants_options (0.2799)

[English](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS_OPTIONS.md) ·
[AGAL2](GRAPHICS_AGAL2.ru.md#fc-02799) ·
[Прежний setter](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.ru.md)

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_set_constants_options(
    FVM_GraphicsDevice *device, FVM_GraphicsShaderStage stage,
    unsigned int first, unsigned int count, const float *values,
    size_t value_count, unsigned int flags);
```

Транзакционная запись float4 в потоке владельца. Срок жизни, точный
размер и конечность компонент — как у прежнего setter. `flags` ноль
или [`FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET`](../include/flashvm/graphics_program.h#L87). Банк вершины 128 (250 с AGAL2_SUBSET с 0.2800); фрагмента
28 при нуле, 64 с AGAL2_SUBSET. Запись нулевой длины допускает NULL
на конце банка. Явный флаг на constrained возвращает [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48);
прочие биты — [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). При потере [FVM_ERROR](../include/flashvm/flashvm.h#L45). Ошибка
диапазона или компоненты не меняет банк.

Наличие привязанной программы или поверхности не требуется. Шейдеры
AGAL1 не читают дополнительные регистры. Привязка/перезагрузка хранит
оба банка; потеря очищает оба увеличенных банка. Структуры ABI
не изменены. Это подготовка нативного ресурса, не объявление Standard.

[Исходник](../src/capi/graphics_program.c) ·
[C90 тест](../tests/graphics_program_agal2_constants.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET` | macro / define | [include/flashvm/graphics_program.h:87](../include/flashvm/graphics_program.h#L87) |
| `fvm_graphics_program_set_constants_options` | function | [include/flashvm/graphics_program.h:190](../include/flashvm/graphics_program.h#L190) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
