# fvm_graphics_texture_create_extended

[English](FVM_GRAPHICS_TEXTURE_CREATE_EXTENDED.md) · [baselineExtended](AVM2_STAGE3D_EXTENDED.ru.md)

```c
FVM_Result fvm_graphics_texture_create_extended(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, unsigned int levels, int rectangle,
    FVM_GraphicsHandle *out);
```

Выделяет разметку extended в текущем бюджете устройства. Только RGBA8, без cube/ATF; constrained возвращает [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). При отказе токен не меняется. Остальные операции используют существующий API.

[Source / Исходник](../src/capi/graphics_texture.c) · [Test / Тест](../tests/graphics_texture_extended.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create_extended` | function | [include/flashvm/graphics_texture.h:93](../include/flashvm/graphics_texture.h#L93) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
