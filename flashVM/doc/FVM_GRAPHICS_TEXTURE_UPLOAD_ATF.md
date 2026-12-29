# fvm_graphics_texture_upload_atf

[Русский](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.ru.md) · [ATF](GRAPHICS_ATF.md) · [Header](../include/flashvm/graphics_atf.h) · [Source](../src/capi/graphics_atf_upload.c)

```c
#include <flashvm/graphics_atf.h>
FVM_Result fvm_graphics_texture_upload_atf(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, const void *data, size_t available_bytes,
    size_t max_scratch_bytes);
```

On the owning device thread, pass a live same-device texture, stable ATF bytes and full accessible span length. Base dimensions and faces must match, target mip count must be at least the encoded count. max_scratch_bytes is the maximum temporary allocation, exactly target texture info.bytes when accepted. A partial chain (including explicitly empty tail of v2/v3) needs provider buffer_read; all updates use one buffer_upload. On non-OK texture, scope and retained counts are unchanged under the provider contract. INVALID_ARGUMENT: invalid token, range, layout or framing; UNSUPPORTED: excluded encoding or missing read; OUT_OF_MEMORY: insufficient scratch cap/allocation; callback failures propagated. No retained pointer, async work or new handle.

Logical DXT1/DXT5 requires matching ATF encoding (mismatch: INVALID_ARGUMENT); ordinary RGBA accepts either. [fvm_graphics_texture_create_encoded](FVM_GRAPHICS_TEXTURE_CREATE_ENCODED.md).

Prefer complete DXT; tags 3 and 5 admit complete ETC1 when DXT is incomplete (tag 5: color followed by independent alpha plane). If neither is complete, use complete PVRTC1 4bpp; if that is incomplete, v3 admits complete ETC2 RGB or EAC RGBA8. An invalid ETC1 differential endpoint returns INVALID_ARGUMENT before any pixels publish, even in the final mip.

[Runnable example](../examples/embedding/graphics_atf/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create_encoded` | function | [include/flashvm/graphics_texture.h:77](../include/flashvm/graphics_texture.h#L77) |
| `fvm_graphics_texture_upload_atf` | function | [include/flashvm/graphics_atf.h:83](../include/flashvm/graphics_atf.h#L83) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
