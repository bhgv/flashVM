# fvm_graphics_device_set_render_texture

[English](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE.md) · [Обзор](GRAPHICS_RENDER_TARGET.ru.md) · [Туториал](../examples/embedding/graphics_draw/README.ru.md)

```c
#include <flashvm/graphics_target.h>
FVM_Result fvm_graphics_device_set_render_texture(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, int with_depth);
```

Библиотека flashvm. Заимствует настроенное активное устройство потока владельца
и токен его живой RGBA8/RGBA16F-текстуры. `face`: 0 для 2D, 0..5 для cube.
`with_depth` строго 0/1. Владение не передаётся. Выбирает mip 0 (одна проба; см. [многовыборочный вариант](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.ru.md));
временная D24S8 (четыре байта/пиксель, depth 1, stencil 0) учитывается
в лимите хранимых байтов устройства. Без callback провайдера и повторного
входа в VM. Отказ проверки или выделения сохраняет прежнюю область.

[FVM_OK](../include/flashvm/flashvm.h#L44): успех.
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): null, неверный флаг depth,
чужой/истёкший/неверного типа токен или неверная грань.
[FVM_ERROR](../include/flashvm/flashvm.h#L45): потерянное/ненастроенное устройство.
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48): нет эталонной поверхности,
чтения геометрии или расширения pipeline. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46):
отказ бюджета или памяти D24S8. Без блокирующего ввода-вывода.

Семантика области и пределы: [эталонная цель](GRAPHICS_RENDER_TARGET.ru.md).
Явный возврат: [fvm_graphics_device_set_render_back](FVM_GRAPHICS_DEVICE_SET_RENDER_BACK.ru.md).

[RGBA16F, 0.2826](GRAPHICS_AGAL2.ru.md#half-scope-02826) — только CPU. Текстура сохраняет собственный физический формат.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_set_render_back` | function | [include/flashvm/graphics_target.h:45](../include/flashvm/graphics_target.h#L45) |
| `fvm_graphics_device_set_render_texture` | function | [include/flashvm/graphics_target.h:35](../include/flashvm/graphics_target.h#L35) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
