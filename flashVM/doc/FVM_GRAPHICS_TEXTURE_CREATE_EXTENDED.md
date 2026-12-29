# fvm_graphics_texture_create_extended

[Русский](FVM_GRAPHICS_TEXTURE_CREATE_EXTENDED.ru.md) · [baselineExtended](AVM2_STAGE3D_EXTENDED.md)

```c
FVM_Result fvm_graphics_texture_create_extended(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, unsigned int levels, int rectangle,
    FVM_GraphicsHandle *out);
```

Allocate the extended layout in the current device budget. RGBA8 only, no cube/ATF; constrained returns [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Failure leaves the token unchanged. Existing upload, sample, target and dispose APIs remain applicable.

[Source / Исходник](../src/capi/graphics_texture.c) · [Test / Тест](../tests/graphics_texture_extended.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create_extended` | function | [include/flashvm/graphics_texture.h:96](../include/flashvm/graphics_texture.h#L96) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
