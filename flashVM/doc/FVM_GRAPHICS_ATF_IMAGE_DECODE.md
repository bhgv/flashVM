# fvm_graphics_atf_image_decode

[Русский](FVM_GRAPHICS_ATF_IMAGE_DECODE.ru.md) · [ATF](GRAPHICS_ATF.md) · [C header](../include/flashvm/graphics_atf.h) · [Source](../src/capi/graphics_atf_image.c)

```c
#include <flashvm/graphics_atf.h>
FVM_Result fvm_graphics_atf_image_decode(const void *data, size_t available_bytes,
    size_t max_rgba_bytes, FVM_GraphicsAtfImage **out);
```

Validate and decode an exact raw ATF prefix from stable data. available_bytes is the accessible length starting at the signature; bytes after the declared prefix are ignored. max_rgba_bytes limits the packed decoded prefix in bytes (not encoded length); it excludes the fixed descriptor, local stack and allocator overhead. The caller can obtain the exact pixel cap with the probe. Success transfers a new immutable image without retaining data or device references. INVALID_ARGUMENT: null/malformed input or output, including invalid ETC1 differential block; UNSUPPORTED: excluded format or incomplete representations; OUT_OF_MEMORY: cap, size overflow or allocation failure. On non-OK *out is unchanged. No I/O or callbacks and no device/VM needed. Call from any worker, keeping input immutable until return; synchronize ownership transfer. Release exactly once with the destroy API.

Related: [fvm_graphics_atf_image_info](FVM_GRAPHICS_ATF_IMAGE_INFO.md) · [fvm_graphics_atf_image_destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.md) · [fvm_graphics_texture_upload_atf_image](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md) · [Probe](FVM_GRAPHICS_ATF_PROBE.md) · [Tutorial](../examples/embedding/graphics_atf/README.md).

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
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
