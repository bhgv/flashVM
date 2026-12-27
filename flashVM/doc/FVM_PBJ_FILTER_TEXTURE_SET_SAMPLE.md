# fvm_pbj_filter_texture_set_sample

[Русский](FVM_PBJ_FILTER_TEXTURE_SET_SAMPLE.ru.md) · [Initialize a set](FVM_PBJ_FILTER_TEXTURE_SET_INIT.md) · [Tutorial](../examples/embedding/pbj_filter_textures/README.md)

## Purpose and declaration

Use an admitted set of detached additional textures as the callback
`FVM_PbjFilterRender.extra`. The table selects an explicit PBJ wire index;
the common C sampler performs nearest or linear sampling with ZERO border.

Header: `flashvm/pbj_filter_textures.h`, FlashVM core C90.

```c
FVM_Result fvm_pbj_filter_texture_set_sample(
    void *opaque, unsigned int index, FVM_PbjTextureFilter filter,
    float x, float y, float *result, size_t count);
```

| Parameter | Meaning |
|---|---|
| opaque | Non-NULL pointer to a live initialized [FVM_PbjFilterTextureSet](../include/flashvm/pbj_filter_textures.h#L26). |
| index | Wire index 0..255. The primary source is absent; the renderer supplies it. |
| filter | [FVM_PBJ_TEXTURE_NEAREST](../include/flashvm/pbj_texture.h#L16) or [FVM_PBJ_TEXTURE_LINEAR](../include/flashvm/pbj_texture.h#L17). |
| x, y | Finite pixel coordinates. First pixel center is (0.5, 0.5). |
| result | Writable array of count float cells; unmodified on failure. |
| count | Exact channel count 1..4 of the selected view. |

For a center outside the texture, return all zero cells; for a valid
center, the common sampler clamps linear taps at the edge.
[`FVM_OK`](../include/flashvm/flashvm.h#L44) indicates a completed sample, [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) an absent
index; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) indicates a null set, out-of-range index,
wrong shape/count, invalid coordinates or selector, and [`FVM_ERROR`](../include/flashvm/flashvm.h#L45)
a nonfinite fetched cell. See the [common texture sampler](PBJ_TEXTURE.md).

No ownership transfer, allocation, script execution or blocking.
Keep the table, its borrowed views and pixels stable through the call.
Parallel readers may share them with distinct writable result arrays.

## Example

```c
request.extra = fvm_pbj_filter_texture_set_sample;
request.extra_opaque = &set;
```

Here request is an initialized [FVM_PbjFilterRender](../include/flashvm/pbj_filter_render.h#L18) and set was admitted
by [fvm_pbj_filter_texture_set_init](FVM_PBJ_FILTER_TEXTURE_SET_INIT.md).
The [native filter](FVM_PBJ_FILTER_RENDER_RGBA8.md) invokes the callback
only for nonprimary indices. [C example](../examples/embedding/pbj_filter_textures/main.c),
[implementation](../src/capi/pbj_filter_textures.c) and
[regression](../tests/pbj_filter_textures.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_filter_texture_set_init` | function | [include/flashvm/pbj_filter_textures.h:42](../include/flashvm/pbj_filter_textures.h#L42) |
| `fvm_pbj_filter_texture_set_sample` | function | [include/flashvm/pbj_filter_textures.h:59](../include/flashvm/pbj_filter_textures.h#L59) |
| `FVM_PBJ_TEXTURE_LINEAR` | enum constant | [include/flashvm/pbj_texture.h:17](../include/flashvm/pbj_texture.h#L17) |
| `FVM_PBJ_TEXTURE_NEAREST` | enum constant | [include/flashvm/pbj_texture.h:16](../include/flashvm/pbj_texture.h#L16) |
| `FVM_PbjFilterRender` | struct | [include/flashvm/pbj_filter_render.h:18](../include/flashvm/pbj_filter_render.h#L18) |
| `FVM_PbjFilterTextureSet` | struct | [include/flashvm/pbj_filter_textures.h:26](../include/flashvm/pbj_filter_textures.h#L26) |
| `FVM_PbjTextureFilter` | enum | [include/flashvm/pbj_texture.h:15](../include/flashvm/pbj_texture.h#L15) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
