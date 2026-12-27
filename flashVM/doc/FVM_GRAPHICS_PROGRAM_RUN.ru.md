# fvm_graphics_program_run

[English](FVM_GRAPHICS_PROGRAM_RUN.md) · [AGAL](GRAPHICS_PROGRAM.ru.md) · [Tutorial](../examples/embedding/graphics_program/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_run(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs *inputs, FVM_GraphicsShaderOutputs *out);
```

Вычисляет один вызов ранее загруженного вершинного или фрагментного плана.

- `device`, `handle`: живая программа этого устройства.
- `stage`: [FVM_GRAPHICS_SHADER_VERTEX](../include/flashvm/graphics_program.h#L23) или [FVM_GRAPHICS_SHADER_FRAGMENT](../include/flashvm/graphics_program.h#L24).
- `inputs`: [FVM_GraphicsShaderInputs](../include/flashvm/graphics_program.h#L30) точного размера, конечные float регистры вызывающего. Проверяются читаемые компоненты.
- `out`: [FVM_GraphicsShaderOutputs](../include/flashvm/graphics_program.h#L41) точного размера, записывается только при успехе.

[FVM_OK](../include/flashvm/flashvm.h#L44) возвращает op/oc, varying вершины либо discard с нулевыми значениями. [FVM_ERROR](../include/flashvm/flashvm.h#L45) для пустой программы; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном токене, стадии, записях, неконечных входах, неопределённой операции или переполнении. Нет выделения, callback, GPU, выборки и растеризации. Регистры binary32, промежуточные double, не эталон точности GPU.

Только поток владельца; синхронный вызов, нет передачи прав владения вызывающему. Доступно в нативном C API v0.2690; не привязано к версии SWF.

## Пример

```c
fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &output);
```

Полный пример проверяет код возврата и освобождает устройство.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_run` | function | [include/flashvm/graphics_program.h:77](../include/flashvm/graphics_program.h#L77) |
| `FVM_GRAPHICS_SHADER_FRAGMENT` | enum constant | [include/flashvm/graphics_program.h:24](../include/flashvm/graphics_program.h#L24) |
| `FVM_GRAPHICS_SHADER_VERTEX` | enum constant | [include/flashvm/graphics_program.h:23](../include/flashvm/graphics_program.h#L23) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:36](../src/capi/graphics_device_internal.h#L36) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsShaderInputs` | struct | [include/flashvm/graphics_program.h:30](../include/flashvm/graphics_program.h#L30) |
| `FVM_GraphicsShaderOutputs` | struct | [include/flashvm/graphics_program.h:41](../include/flashvm/graphics_program.h#L41) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:21](../include/flashvm/graphics_program.h#L21) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
