# fvm_graphics_texture_is_rectangle

[English](FVM_GRAPHICS_TEXTURE_IS_RECTANGLE.md) · [RectangleTexture](AVM2_RECTANGLE_TEXTURE.ru.md)

```c
FVM_Result fvm_graphics_texture_is_rectangle(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, int *out);
```

Узнать неизменяемый признак прямоугольника живой текстуры в потоке владельца, включая степени двойки. [FVM_OK](../include/flashvm/flashvm.h#L44) записывает 1 для rectangle, 0 для обычной/cube. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для null out, чужого, удалённого или нетекстурного токена; out неизменен. Без выделения и callback.

[Source / Исходник](../src/capi/graphics_texture_rectangle.c) · [C90 test / Тест](../tests/graphics_rectangle_texture.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_is_rectangle` | function | [include/flashvm/graphics_texture.h:176](../include/flashvm/graphics_texture.h#L176) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
