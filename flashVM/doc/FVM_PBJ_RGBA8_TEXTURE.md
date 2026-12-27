# fvm_pbj_rgba8_texture

[Русский](FVM_PBJ_RGBA8_TEXTURE.ru.md) · [PBJ sampler](PBJ_GRID.md) · [Tutorial](../examples/embedding/pbj_rgba/README.md)

## Purpose

Copy a host-owned straight-alpha RGBA8 image into normalized float texture
cells for the PBJ CPU sampler. A raster worker can snapshot storage with a
padded row pitch without creating an AVM2 BitmapData. Input bytes are copied,
not borrowed after the call. The operation retains RGB even for zero alpha;
it does not perform premultiplication or color-space conversion.

## Syntax

Include [flashvm/pbj_rgba.h](../include/flashvm/pbj_rgba.h) and link FlashVM's C
PBJ conversion implementation, or the FlashVM library.

```c
FVM_Result fvm_pbj_rgba8_texture(
    const unsigned char *rgba, size_t rgba_count,
    size_t width, size_t height, size_t stride,
    unsigned int channels, float *cells, size_t cell_count);
```

| Parameter | Meaning |
| --- | --- |
| rgba | Read-only RGBA8 bytes, starting at row zero. Non-null. |
| rgba_count | Available bytes. At least (height - 1) × stride + width × 4. |
| width, height | Positive pixel extents. |
| stride | Distance in bytes between row starts; at least width × 4. |
| channels | Integer 1–4, first channels in RGBA order (R, RG, RGB, RGBA). |
| cells | Writable packed float array, non-null. |
| cell_count | Exactly width × height × channels, with representable byte size. |

No defaults or optional parameters. Padding, including optional last-row
padding, is not read. Each selected byte becomes its value divided by 255 as
a float.

## Result and lifetime

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): all cells were written in row-major order.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): invalid pointer, dimensions, stride, capacity,
  channel count or overflow; no output cell changes.

There are no allocations, callbacks, blocking operations or retained
references. Buffers must not overlap. The caller must prevent concurrent
writes and provide valid memory for the declared capacities. For cancellation
and memory limits, admit each row or tile before invoking this routine; it
does not consult the VM budget. The routine works with C90 and C++98 clients
independently of graphics backend, AVM2, interpreter or JIT.

## Example and related functions

The [runnable tutorial](../examples/embedding/pbj_rgba/main.c) uses two
padded rows and copies both RGBA pixels:

```c
unsigned char input[12] = {255, 0, 0, 255, 99, 99, 99, 99, 0, 255, 0, 128};
float texels[8];
FVM_Result result = fvm_pbj_rgba8_texture(input, sizeof(input), 1, 2, 8,
    4, texels, 8);
```

The first texel is red with full alpha; the second is green with alpha
128/255. The caller can construct a texture view over these cells for
[fvm_pbj_texture_sample](FVM_PBJ_TEXTURE_SAMPLE.md). See
[fvm_pbj_float_rgba8_region](FVM_PBJ_FLOAT_RGBA8_REGION.md) for the reverse
direction, [implementation](../src/capi/pbj_rgba.c), and
[tests](../tests/pbj_rgba.c). This operation does not itself apply a ShaderFilter
to a display list.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_float_rgba8_region` | function | [include/flashvm/pbj_rgba.h:61](../include/flashvm/pbj_rgba.h#L61) |
| `fvm_pbj_rgba8_texture` | function | [include/flashvm/pbj_rgba.h:45](../include/flashvm/pbj_rgba.h#L45) |
| `fvm_pbj_texture_sample` | function | [include/flashvm/pbj_texture.h:54](../include/flashvm/pbj_texture.h#L54) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
