# fvm_graphics_vertex_bind

[English](FVM_GRAPHICS_VERTEX_BIND.md) · [Geometry](GRAPHICS_VERTEX.ru.md) · [Tutorial](../examples/embedding/graphics_buffers/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_vertex.h>
FVM_Result fvm_graphics_vertex_bind(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle handle, unsigned int offset, FVM_GraphicsVertexFormat format);
```

Установить входной слот AGAL устройства `device`. `slot` — 0–7,
`handle` — живой VERTEX_F32 того же устройства; `offset` — число 32-битных
слов от начала любой вершины, `format` — FLOAT_1..FLOAT_4 (1–4 слова)
или BYTES_4 (одно слово). Весь диапазон должен помещаться в шаг вершины.
Для отвязки передать полностью нулевой handle, offset=0, format=NONE.
Поверхность и расширение чтения не нужны.

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует новый слот; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный слот/тип,
чужой/истёкший токен, смещение или формат; потерянное устройство — [FVM_ERROR](../include/flashvm/flashvm.h#L45).
При отказе слот сохраняется. Слабый нативный токен не удерживает ресурс:
удаление и потеря очищают связанные слоты. Перенастройка и загрузка сохраняют привязки.
Только поток владельца; без выделения, блокирующего callback, преобразования и рисования.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_vertex_bind` | function | [include/flashvm/graphics_vertex.h:88](../include/flashvm/graphics_vertex.h#L88) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:58](../src/capi/graphics_device_internal.h#L58) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsVertexFormat` | enum | [include/flashvm/graphics_vertex.h:60](../include/flashvm/graphics_vertex.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
