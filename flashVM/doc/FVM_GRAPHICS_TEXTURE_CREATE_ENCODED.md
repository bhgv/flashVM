# fvm_graphics_texture_create_encoded

[Русский](FVM_GRAPHICS_TEXTURE_CREATE_ENCODED.ru.md)

Native C90 owner-thread API; [header](../include/flashvm/graphics_texture.h).

```c
FVM_Result fvm_graphics_texture_create_encoded(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, unsigned int faces,
    unsigned int levels, FVM_GraphicsTextureEncoding encoding,
    FVM_GraphicsHandle *out);
```

Dimensions, faces and levels follow [fvm_graphics_texture_create](FVM_GRAPHICS_TEXTURE_CREATE.md). Zero levels selects the whole chain. encoding: RGBA (0), DXT1 (1), DXT5 (2), immutable per token. RGBA/DXT1/DXT5 layout and budget use the full RGBA8 chain. DXT1/5 accept matching raw ATF tags (tag 3 permits complete ETC1); ordinary pixel upload and RTT are unsupported. RGBA retains existing uploads. Invalid encoding/arguments return INVALID_ARGUMENT; resource exhaustion/provider failure follow the existing contract. out is unchanged on failure. Release with [fvm_graphics_texture_dispose](FVM_GRAPHICS_TEXTURE_DISPOSE.md).

[ATF](GRAPHICS_ATF.md) · [AGAL](GRAPHICS_AGAL_TEXTURE.md).

Since 0.2822 [FVM_GRAPHICS_TEXTURE_RGBA16F](../include/flashvm/graphics_texture.h#L65) (3) selects native storage, not an AGAL wire code. Built-in nonconstrained CPU only; eight bytes/texel, same POT/mip rules and budget. [Layout](FVM_GRAPHICS_TEXTURE_LAYOUT_HALF.md), [upload](FVM_GRAPHICS_TEXTURE_UPLOAD_HALF.md) and [read](FVM_GRAPHICS_TEXTURE_READ_HALF.md). Non-CPU/constrained returns [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). ATF and ordinary upload/read remain unavailable. For scoped drawing see [RGBA16F, 0.2826](GRAPHICS_AGAL2.md#half-scope-02826); [native MRT](GRAPHICS_AGAL2.md#rgba16f-mrt-02823) since 0.2823.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:53](../include/flashvm/graphics_texture.h#L53) |
| `fvm_graphics_texture_create_encoded` | function | [include/flashvm/graphics_texture.h:77](../include/flashvm/graphics_texture.h#L77) |
| `fvm_graphics_texture_dispose` | function | [include/flashvm/graphics_texture.h:151](../include/flashvm/graphics_texture.h#L151) |
| `FVM_GRAPHICS_TEXTURE_RGBA16F` | enum constant | [include/flashvm/graphics_texture.h:65](../include/flashvm/graphics_texture.h#L65) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureEncoding` | enum | [include/flashvm/graphics_texture.h:60](../include/flashvm/graphics_texture.h#L60) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
