# fvm_graphics_device_read_reference_depth

[English](FVM_GRAPHICS_DEVICE_READ_REFERENCE_DEPTH.md) · [Обзор](GRAPHICS_DEPTH.ru.md)

```c
#include <flashvm/graphics_depth.h>
FVM_Result fvm_graphics_device_read_reference_depth(const FVM_GraphicsDevice *device,
    void *out, size_t capacity);
```

Копировать текущую D24S8 активной цели вызывающему по четыре байта на пробу в порядке проб каждого пикселя, строки сверху. Первые три байта little-endian округлённой unorm глубины, затем stencil. capacity не меньше width*height*4, умноженного на [число проб](FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.ru.md); нет поверхности — [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Отказ сохраняет выход. Синхронно в потоке владельца; нет front-поверхности или present.

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_read_reference_depth` | function | [include/flashvm/graphics_depth.h:54](../include/flashvm/graphics_depth.h#L54) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
