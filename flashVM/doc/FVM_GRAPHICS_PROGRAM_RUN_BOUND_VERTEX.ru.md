# fvm_graphics_program_run_bound_vertex

[English](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX.md) · [Geometry](GRAPHICS_VERTEX.ru.md) · [Tutorial](../examples/embedding/graphics_buffers/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_vertex.h>
FVM_Result fvm_graphics_program_run_bound_vertex(FVM_GraphicsDevice *device,
    size_t vertex, FVM_GraphicsShaderOutputs *out);
```

Вычислить одну вершину загруженной пары AGAL1, выбранной на `device`. `vertex` —
индекс от нуля в связанных буферах; обязательные va определяет принятый план,
а не вызывающий. Программе без чтения атрибутов не нужно расширение геометрии.
Копируется текущий банк vc, не константы вызывающего. Установить
`out->struct_size` = sizeof(*out); при [FVM_OK](../include/flashvm/flashvm.h#L44) выдаются clip-позиция (op) и varying.
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — нет программы или обязательной привязки. Неверный out/диапазон —
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47); потеря, отказ провайдера или вычислителя передаются аналогично
[vertex_read](FVM_GRAPHICS_VERTEX_READ.ru.md) и [program_run](FVM_GRAPHICS_PROGRAM_RUN.ru.md).
Любой отказ сохраняет out. Повторная загрузка меняет обязательные слоты; удаление
буфера аннулирует его привязку. Только поток владельца; синхронные чтения,
ограниченный стек, без растеризации, обхода индексов, вызова фрагмента и GPU.

С 0.2804 прежний ABI отклоняет возможные чтения/записи v8/v9 до вызова. Для таких планов используйте [полный интерфейс](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX2.ru.md). Выбранные банки заимствуются на время синхронного вызова потока владельца.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_run_bound_vertex` | function | [include/flashvm/graphics_vertex.h:120](../include/flashvm/graphics_vertex.h#L120) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsShaderOutputs` | struct | [include/flashvm/graphics_program.h:45](../include/flashvm/graphics_program.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
