# fvm_graphics_program_run_extended (0.2800)

[English](FVM_GRAPHICS_PROGRAM_RUN_EXTENDED.md) · [AGAL2](GRAPHICS_AGAL2.ru.md#vc-02800) ·
[Прежний вызов](FVM_GRAPHICS_PROGRAM_RUN.ru.md)

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_run_extended(
    FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs *inputs,
    const FVM_GraphicsShaderConstantBank *bank, FVM_GraphicsShaderOutputs *out);
```

Вычислить загруженную программу своего устройства эталонным CPU.
Device/handle/stage выбирают ту же проверенную неизменяемую стадию, что
и [fvm_graphics_program_run](../include/flashvm/graphics_program.h#L122). Передать отдельные заимствованные записи
входа, банка и выхода точного размера; struct_size каждой равен sizeof
записи. Атрибуты и varying берутся из inputs; inputs.constants
игнорируется. Записать нужные конечные float4 в bank.rows; проверяются
только читаемые компоненты. Банк имеет 250 строк, а фактическая стадия
ограничивает чтение независимо (128/28 AGAL1, 250/64 нативного
подмножества AGAL2). Неявного повышения версии нет.

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует полный выход. Неверный токен, стадия, null, размер,
выход за пределы или неконечное чтение дают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47).
Незагруженная программа даёт [FVM_ERROR](../include/flashvm/flashvm.h#L45). Ошибки семплера/провайдера
возвращаются общим вычислителем. При отказе выход неизменен.
Записи не удерживаются, не выделяются и не меняются, кроме успешного
выхода. Только поток владельца; без GPU и растрового вывода.
Старые структуры C ABI неизменны.

[Реализация](../src/capi/graphics_program_execute.c) ·
[C90 проверка](../tests/graphics_program_agal2_vertex_constants.c).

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
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsShaderConstantBank` | struct | [include/flashvm/graphics_program.h:129](../include/flashvm/graphics_program.h#L129) |
| `FVM_GraphicsShaderInputs` | struct | [include/flashvm/graphics_program.h:34](../include/flashvm/graphics_program.h#L34) |
| `FVM_GraphicsShaderOutputs` | struct | [include/flashvm/graphics_program.h:45](../include/flashvm/graphics_program.h#L45) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
