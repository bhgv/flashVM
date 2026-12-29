# fvm_graphics_vertex_read

[English](FVM_GRAPHICS_VERTEX_READ.md) · [Geometry](GRAPHICS_VERTEX.ru.md) · [Tutorial](../examples/embedding/graphics_buffers/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_vertex.h>
FVM_Result fvm_graphics_vertex_read(FVM_GraphicsDevice *device,
    size_t vertex, unsigned int mask, FVM_GraphicsShaderInputs *out);
```

Прочитать одну вершину `vertex` (индекс от нуля) из связанных слотов `device`.
`mask` — бит i для va[i] (0–7); ноль не читает ничего. До callback проверить
весь выбор: выбранный слот должен существовать и содержать эту вершину.
Установить `out->struct_size` = sizeof(*out). [FVM_OK](../include/flashvm/flashvm.h#L44) меняет только attributes;
constants и varyings сохраняются. Недостающие компоненты и невыбранные слоты:
(0,0,0,1). Float — точное копирование битов binary32 на допустимых little/big-endian
хостах. BYTES_4 преобразует wire-байты по возрастанию смещения в xyzw, каждый /255.
Неконечные биты сохраняются; вычислитель AGAL отклоняет неконечные читаемые компоненты.

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — указатель/размер/маска/диапазон; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — нет
выбранного слота; [FVM_ERROR](../include/flashvm/flashvm.h#L45) — потеря или ошибка провайдера; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) —
неподдержанный float или отсутствие callback геометрии. Остальные ошибки провайдера
передаются. Все ошибки сохраняют выход, даже отказ позднего callback.
Только поток владельца, ограниченный стек, синхронный callback. Без рисования и GPU.
Здесь определён нативный порядок байтов; точное сравнение с Adobe для BYTES_4
и недостающих компонент ещё предстоит.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_vertex_read` | function | [include/flashvm/graphics_vertex.h:110](../include/flashvm/graphics_vertex.h#L110) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsShaderInputs` | struct | [include/flashvm/graphics_program.h:34](../include/flashvm/graphics_program.h#L34) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
