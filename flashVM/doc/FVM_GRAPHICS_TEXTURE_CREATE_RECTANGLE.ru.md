# fvm_graphics_texture_create_rectangle

[English](FVM_GRAPHICS_TEXTURE_CREATE_RECTANGLE.md) · [RectangleTexture](AVM2_RECTANGLE_TEXTURE.ru.md)

```c
FVM_Result fvm_graphics_texture_create_rectangle(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, FVM_GraphicsHandle *out);
```

Выделить обнулённый RGBA8 в бюджете устройства, одна грань и уровень. Стороны 1..2048, целые произвольные. Device и out не null; constrained возвращает [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Исчерпание бюджета или отказ провайдера без публикации токена. Только поток владельца; ABI провайдера не изменён. Привязка, загрузка, чтение, render и dispose прежними вызовами. Repeat/mip, streaming и ATF не поддержаны.

[Source / Исходник](../src/capi/graphics_texture_rectangle.c) · [C90 test / Тест](../tests/graphics_rectangle_texture.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create_rectangle` | function | [include/flashvm/graphics_texture.h:148](../include/flashvm/graphics_texture.h#L148) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
