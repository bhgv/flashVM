# fvm_graphics_texture_upload_atf_image_at

[Русский](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE_AT.ru.md) · [ATF](GRAPHICS_ATF.md) · [Header](../include/flashvm/graphics_atf.h) · [Implementation](../src/capi/graphics_atf_image_upload.c)

```c
#include <flashvm/graphics_atf.h>
FVM_Result fvm_graphics_texture_upload_atf_image_at(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int first_level,
    const FVM_GraphicsAtfImage *image, size_t max_scratch_bytes);
```

Use the FlashVM native C graphics API to publish a separately decoded image in a contiguous mip range (for example, decode an independent 2×2 ATF and place it in mip 1 of a 4×4 texture). This operation does not interpret sparse ATF payloads or supply missing source bytes.

- `device`: live graphics device, called on its owner thread.
- `texture`: live same-device texture token. It must have the same number of faces as the image and admit its logical encoding (RGBA accepts either raw tag; DXT1 requires 3, DXT5 requires 5).
- `first_level`: zero-based first destination mip. Its width and height must match the image base, and the complete decoded chain must fit in the remaining levels. For cubes all six faces use that same range.
- `image`: live borrowed immutable decoded image, reusable on success or failure. Caller must exclude concurrent destruction.
- `max_scratch_bytes`: byte cap on one full destination temporary copy; zero is sufficient only for full coverage. Partial ranges require a provider read callback. Fixed stack, borrowed image and retained texture are not included.

Returns OK on one successful atomic owner publication; INVALID_ARGUMENT on null/incompatible/lost/foreign/disposed token or invalid range; OUT_OF_MEMORY on scratch budget/allocation failure; UNSUPPORTED when partial coverage lacks a read callback. Read/write callback errors are propagated. Under the provider atomic-write contract errors leave the target unchanged. Other mips retain their bytes at publication time. Successful updates including level zero dirty the active affected MSAA scope; updates starting later preserve existing level-zero samples. Synchronous, no new token or ownership transfer.

```c
/* image is a decoded 2x2 single-level texture, destination is 4x4 RGBA
 * with a full three-level chain (84 bytes). */
FVM_Result result = fvm_graphics_texture_upload_atf_image_at(
    device, texture, 1, image, 84);
```

The previous [prefix upload](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md) is equivalent to passing zero. See [decode](FVM_GRAPHICS_ATF_IMAGE_DECODE.md), [destruction](FVM_GRAPHICS_ATF_IMAGE_DESTROY.md), [cube range test](../tests/graphics_atf_image_fixture.inc), [provider failures](../tests/graphics_atf_image_provider_fixture.inc) and [MSAA regression](../tests/graphics_multisample.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_upload_atf_image_at` | function | [include/flashvm/graphics_atf.h:152](../include/flashvm/graphics_atf.h#L152) |
| `FVM_GraphicsAtfImage` | struct | [src/capi/graphics_atf_image_private.h:12](../src/capi/graphics_atf_image_private.h#L12) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:61](../src/capi/graphics_device_internal.h#L61) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
