# fvm_graphics_program_run_fragment2

[English](FVM_GRAPHICS_PROGRAM_RUN_FRAGMENT2.md) · [AGAL2](GRAPHICS_AGAL2.ru.md#mrt-results-02816) · [Source / Исходник](../src/capi/graphics_program_fragment.inc)

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_run_fragment2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle,
    const FVM_GraphicsShaderInputs2 *inputs,
    FVM_GraphicsShaderFragmentOutputs2 *out);
```

Использует переданную живую программу и явные константы. Переопределения sampler действуют только у привязанной программы. Синхронный вызов из потока владельца (с 0.2816). Обе записи требуют точный struct_size. Конечными должны быть только реально читаемые компоненты входа.

- colors_written: бит n означает oc[n], n=0..3. Неиспользуемые цвета нулевые.
- depth_written: неноль при наличии od.x. depth — конечное исходное значение, не ограниченный D24.
- discarded: неноль при KIL; все цвета, маски и глубина нулевые.
- [FVM_OK](../include/flashvm/flashvm.h#L44) публикует всю запись. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном размере, handle, неконечных входах/ошибке области. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) для производных, требующих растровый контекст. Ошибки устройства/привязки/провайдера передаются; при любом отказе выход неизменен.

Цели не изменяются; явный TEX использует LOD 0 плюс bias. Старые одноцветные API не усекают MRT/глубину. Допуск гостя и GPU не подразумевается.

[Другой вызов](FVM_GRAPHICS_PROGRAM_RUN_BOUND_FRAGMENT2.ru.md) · [Исполняемая регрессия](../tests/graphics_program_agal2_mrt.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_run_fragment2` | function | [include/flashvm/graphics_program2.h:75](../include/flashvm/graphics_program2.h#L75) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsShaderFragmentOutputs2` | struct | [include/flashvm/graphics_program2.h:58](../include/flashvm/graphics_program2.h#L58) |
| `FVM_GraphicsShaderInputs2` | struct | [include/flashvm/graphics_program2.h:21](../include/flashvm/graphics_program2.h#L21) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
