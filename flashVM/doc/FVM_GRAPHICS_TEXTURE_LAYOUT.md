# fvm_graphics_texture_layout

[Русский](FVM_GRAPHICS_TEXTURE_LAYOUT.ru.md) · [Texture storage](GRAPHICS_TEXTURE.md) ·
[Create](FVM_GRAPHICS_TEXTURE_CREATE.md)

## Syntax

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_layout(unsigned int width, unsigned int height,
    unsigned int faces, unsigned int levels, FVM_GraphicsTextureInfo *out);
```

Library: FlashVM. The function computes exactly the logical storage required
by create without allocating, invoking providers or creating a context.
Use it to check your memory/work budget before resource creation.

| Parameter | Meaning |
| --- | --- |
| width, height | Pixel dimensions, positive powers of two, at most 2048. |
| faces | [FVM_GRAPHICS_TEXTURE_2D](../include/flashvm/graphics_texture.h#L15) (1) or [FVM_GRAPHICS_TEXTURE_CUBE](../include/flashvm/graphics_texture.h#L16) (6); a cube must be square. |
| levels | 0 = full mip chain to 1×1; otherwise positive prefix length including mip zero. |
| out | Caller-owned writable [FVM_GraphicsTextureInfo](../include/flashvm/graphics_texture.h#L21); initialize struct_size to sizeof(*out). |

Returns [FVM_OK](../include/flashvm/flashvm.h#L44) with dimensions, actual levels, total bytes per face and total
bytes for all faces. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers null output, size mismatch,
invalid dimensions/faces/levels or logical byte-cap overflow. On any failure
the entire output is unchanged. No synchronization, allocation, device,
or blocking. Callable from any host thread using independent output storage.
Success does not reserve storage or guarantee creation within a device budget.

```c
FVM_GraphicsTextureInfo info;
info.struct_size = sizeof(info);
if (fvm_graphics_texture_layout(4, 2, FVM_GRAPHICS_TEXTURE_2D, 0, &info) == FVM_OK) {
    /* info.levels == 3; info.bytes == 44 */
}
```

See [independent layout test](../tests/graphics_texture_fixture.inc) and
[implementation](../src/capi/graphics_texture.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_TEXTURE_2D` | macro / define | [include/flashvm/graphics_texture.h:15](../include/flashvm/graphics_texture.h#L15) |
| `FVM_GRAPHICS_TEXTURE_CUBE` | macro / define | [include/flashvm/graphics_texture.h:16](../include/flashvm/graphics_texture.h#L16) |
| `fvm_graphics_texture_layout` | function | [include/flashvm/graphics_texture.h:118](../include/flashvm/graphics_texture.h#L118) |
| `FVM_GraphicsTextureInfo` | struct | [include/flashvm/graphics_texture.h:21](../include/flashvm/graphics_texture.h#L21) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
