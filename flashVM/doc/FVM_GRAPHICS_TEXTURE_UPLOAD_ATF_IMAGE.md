# fvm_graphics_texture_upload_atf_image

[Русский](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md) · [ATF](GRAPHICS_ATF.md) · [C header](../include/flashvm/graphics_atf.h) · [Source](../src/capi/graphics_atf_image_upload.c)

```c
#include <flashvm/graphics_atf.h>
FVM_Result fvm_graphics_texture_upload_atf_image(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, const FVM_GraphicsAtfImage *image, size_t max_scratch_bytes);
```

Call on the owner thread of device, with a live same-device texture token, and a live borrowed immutable image. Dimensions/faces and logical encoding must match (RGBA admits either raw tag; DXT1/5 require 3/5). Target levels must be at least the image count. With equal counts, the packed image is uploaded in one provider callback without reading or scratch; max_scratch_bytes may be zero. Otherwise the owner reads the full current texture and replaces the present prefix of each face, preserving its current tail. max_scratch_bytes must cover the full destination byte count; missing buffer_read is UNSUPPORTED. INVALID_ARGUMENT for null/incompatible/lost/disposed/foreign token; OUT_OF_MEMORY for insufficient cap/allocation; provider status propagated. Under the provider atomic-write contract failures leave texture and active multisample state unchanged; successful publication marks an active affected MSAA target dirty. No new retained device storage or ownership transfer. Do not destroy image during call; image remains reusable across compatible devices. The call is synchronous; no guest events or background queue are implemented.

Related: [fvm_graphics_atf_image_decode](FVM_GRAPHICS_ATF_IMAGE_DECODE.md) · [fvm_graphics_atf_image_info](FVM_GRAPHICS_ATF_IMAGE_INFO.md) · [fvm_graphics_atf_image_destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.md) · [Probe](FVM_GRAPHICS_ATF_PROBE.md) · [Tutorial](../examples/embedding/graphics_atf/README.md).

[Select a destination mip offset](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE_AT.md).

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
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:61](../src/capi/graphics_device_internal.h#L61) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
