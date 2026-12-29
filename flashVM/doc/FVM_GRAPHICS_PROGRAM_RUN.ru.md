# fvm_graphics_program_run

[English](FVM_GRAPHICS_PROGRAM_RUN.md) · [AGAL](GRAPHICS_PROGRAM.ru.md) · [Tutorial](../examples/embedding/graphics_program/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_run(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs *inputs, FVM_GraphicsShaderOutputs *out);
```

Вычисляет один вызов ранее загруженного вершинного или фрагментного плана.

- `device`, `handle`: живая программа этого устройства.
- `stage`: [FVM_GRAPHICS_SHADER_VERTEX](../include/flashvm/graphics_program.h#L27) или [FVM_GRAPHICS_SHADER_FRAGMENT](../include/flashvm/graphics_program.h#L28).
- `inputs`: [FVM_GraphicsShaderInputs](../include/flashvm/graphics_program.h#L34) точного размера, конечные float регистры вызывающего. Проверяются читаемые компоненты.
- `out`: [FVM_GraphicsShaderOutputs](../include/flashvm/graphics_program.h#L45) точного размера, записывается только при успехе.

[FVM_OK](../include/flashvm/flashvm.h#L44) возвращает op/oc, varying вершины либо discard с нулевыми значениями. [FVM_ERROR](../include/flashvm/flashvm.h#L45) для пустой программы; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном токене, стадии, записях, неконечных входах, неопределённой операции или переполнении. Нет выделения, GPU и растеризации. [tex](GRAPHICS_AGAL_TEXTURE.ru.md) использует слоты с синхронным чтением; пустой слот [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49), нет чтения [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48); ошибки провайдера передаются. Регистры binary32, промежуточные double, не эталон точности GPU.

Только поток владельца; синхронный вызов, нет передачи прав владения вызывающему. Доступно в нативном C API v0.2690; не привязано к версии SWF.

## Пример

```c
fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &output);
```

Полный пример проверяет код возврата и освобождает устройство.

0.2800: обращения AGAL2 за пределы 128 констант этого входа отклоняются, даже если шейдер успешно принят. Для полного банка см. [fvm_graphics_program_run_extended](FVM_GRAPHICS_PROGRAM_RUN_EXTENDED.ru.md).

С 0.2804 прежний ABI отклоняет возможные чтения/записи v8/v9 до вызова. Для таких планов используйте [полный интерфейс](FVM_GRAPHICS_PROGRAM_RUN2.ru.md). Выбранные банки заимствуются на время синхронного вызова потока владельца.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_run` | function | [include/flashvm/graphics_program.h:122](../include/flashvm/graphics_program.h#L122) |
| `fvm_graphics_program_run_extended` | function | [include/flashvm/graphics_program.h:142](../include/flashvm/graphics_program.h#L142) |
| `FVM_GRAPHICS_SHADER_FRAGMENT` | enum constant | [include/flashvm/graphics_program.h:28](../include/flashvm/graphics_program.h#L28) |
| `FVM_GRAPHICS_SHADER_VERTEX` | enum constant | [include/flashvm/graphics_program.h:27](../include/flashvm/graphics_program.h#L27) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsShaderInputs` | struct | [include/flashvm/graphics_program.h:34](../include/flashvm/graphics_program.h#L34) |
| `FVM_GraphicsShaderOutputs` | struct | [include/flashvm/graphics_program.h:45](../include/flashvm/graphics_program.h#L45) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
