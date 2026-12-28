# fvm_graphics_atf_image_destroy

[Русский](FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md) · [ATF](GRAPHICS_ATF.md) · [C header](../include/flashvm/graphics_atf.h) · [Source](../src/capi/graphics_atf_image.c)

```c
#include <flashvm/graphics_atf.h>
void fvm_graphics_atf_image_destroy(FVM_GraphicsAtfImage *image);
```

Release the single owned allocation returned by successful image decode. NULL is accepted. No result or callback; no associated texture is destroyed. Do not pass an already released or foreign pointer. May run on any thread only after synchronization excludes all readers and uploads. The caller owns the responsibility to clear its pointer; the function cannot clear copies. No connection to the lifetime of a VM or graphics device.

Related: [fvm_graphics_atf_image_decode](FVM_GRAPHICS_ATF_IMAGE_DECODE.md) · [fvm_graphics_atf_image_info](FVM_GRAPHICS_ATF_IMAGE_INFO.md) · [fvm_graphics_texture_upload_atf_image](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md) · [Probe](FVM_GRAPHICS_ATF_PROBE.md) · [Tutorial](../examples/embedding/graphics_atf/README.md).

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
<!-- source-links:end -->
