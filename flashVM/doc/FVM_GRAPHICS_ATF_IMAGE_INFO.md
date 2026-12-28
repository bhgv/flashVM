# fvm_graphics_atf_image_info

[Русский](FVM_GRAPHICS_ATF_IMAGE_INFO.ru.md) · [ATF](GRAPHICS_ATF.md) · [C header](../include/flashvm/graphics_atf.h) · [Source](../src/capi/graphics_atf_image.c)

```c
#include <flashvm/graphics_atf.h>
FVM_Result fvm_graphics_atf_image_info(const FVM_GraphicsAtfImage *image,
    FVM_GraphicsAtfInfo *out);
```

image is borrowed and must be live. Set out->struct_size to sizeof(*out). Success copies the validated encoded prefix length, wire format, width/height in pixels, face count, stored mip count and packed decoded byte count. INVALID_ARGUMENT for null pointers or wrong struct size; out unchanged on failure. No allocation, I/O, device access or ownership transfer. Multiple threads may read a published immutable image concurrently; the caller must exclude destruction. Use these dimensions to create a texture and the stored level count to select direct zero-scratch publication.

Related: [fvm_graphics_atf_image_decode](FVM_GRAPHICS_ATF_IMAGE_DECODE.md) · [fvm_graphics_atf_image_destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.md) · [fvm_graphics_texture_upload_atf_image](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md) · [Probe](FVM_GRAPHICS_ATF_PROBE.md) · [Tutorial](../examples/embedding/graphics_atf/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_image_decode` | function | [include/flashvm/graphics_atf.h:103](../include/flashvm/graphics_atf.h#L103) |
| `fvm_graphics_atf_image_destroy` | function | [include/flashvm/graphics_atf.h:120](../include/flashvm/graphics_atf.h#L120) |
| `fvm_graphics_atf_image_info` | function | [include/flashvm/graphics_atf.h:113](../include/flashvm/graphics_atf.h#L113) |
| `fvm_graphics_texture_upload_atf_image` | function | [include/flashvm/graphics_atf.h:134](../include/flashvm/graphics_atf.h#L134) |
| `FVM_GraphicsAtfImage` | struct | [src/capi/graphics_atf_image_private.h:12](../src/capi/graphics_atf_image_private.h#L12) |
| `FVM_GraphicsAtfInfo` | struct | [include/flashvm/graphics_atf.h:27](../include/flashvm/graphics_atf.h#L27) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
