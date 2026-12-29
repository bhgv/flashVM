# fvm_graphics_buffer_read_elements

[English](FVM_GRAPHICS_BUFFER_READ_ELEMENTS.md) · [Geometry](GRAPHICS_VERTEX.ru.md) · [Tutorial](../examples/embedding/graphics_buffers/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_vertex.h>
FVM_Result fvm_graphics_buffer_read_elements(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, size_t start, size_t count, void *dst, size_t bytes);
```

Скопировать целые элементы живого типизированного буфера `device`. `handle` —
его токен VERTEX_F32 или INDEX_U16. `start` — индекс исходного элемента от нуля,
`count` — число элементов, `bytes` равно count, умноженному на неизменяемый шаг
(см. [buffer_info](FVM_GRAPHICS_BUFFER_INFO.ru.md)). `dst` — указатель на точный
записываемый диапазон; при нулевом count допустим null, в том числе за последним элементом.

[FVM_OK](../include/flashvm/flashvm.h#L44) означает синхронную копию wire-байтов little endian; указатель провайдера не выдаётся.
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — RAW, чужой/истёкший токен, потеря, неверная разметка, диапазон,
размер или null при ненулевом объёме. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — нет callback геометрии для
ненулевого чтения. Ошибка провайдера передаётся; договор сохраняет dst при отказе.
Нулевой объём не вызывает провайдер. Только поток владельца; callback может блокировать.
Без выделения, преобразования и рисования.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_read_elements` | function | [include/flashvm/graphics_vertex.h:54](../include/flashvm/graphics_vertex.h#L54) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
