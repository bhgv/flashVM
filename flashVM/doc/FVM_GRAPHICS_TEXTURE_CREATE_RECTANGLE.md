# fvm_graphics_texture_create_rectangle

[Русский](FVM_GRAPHICS_TEXTURE_CREATE_RECTANGLE.ru.md) · [RectangleTexture](AVM2_RECTANGLE_TEXTURE.md)

```c
FVM_Result fvm_graphics_texture_create_rectangle(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, FVM_GraphicsHandle *out);
```

Allocate zero-filled RGBA8 in the existing device budget, one face and one level. Both sides 1..2048, arbitrary integer. The device and output must be nonnull; constrained devices return [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Budget exhaustion or provider refusal propagates without publishing a handle. Owner thread only; no provider ABI change. Bind, upload, read, render and dispose through the existing texture calls. Repeat/mip, streaming and ATF are not supported.

[Source / Исходник](../src/capi/graphics_texture_rectangle.c) · [C90 test / Тест](../tests/graphics_rectangle_texture.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create_rectangle` | function | [include/flashvm/graphics_texture.h:171](../include/flashvm/graphics_texture.h#L171) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
