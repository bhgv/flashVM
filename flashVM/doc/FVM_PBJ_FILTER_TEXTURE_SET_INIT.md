# fvm_pbj_filter_texture_set_init

[Русский](FVM_PBJ_FILTER_TEXTURE_SET_INIT.ru.md) · [PBJ native filter](FVM_PBJ_FILTER_RENDER_RGBA8.md) · [Tutorial](../examples/embedding/pbj_filter_textures/README.md)

## Purpose

Admit a complete set of secondary Pixel Bender textures once, before a
detached renderer executes its pixel grid. The primary RGBA source is
supplied by the filter renderer itself. A compact borrowed table maps every
other declared wire index to a packed float view without VM objects or
hidden allocation.

## Declaration

Header: `flashvm/pbj_filter_textures.h`. Library: FlashVM core, C90 / C++98.

```c
FVM_Result fvm_pbj_filter_texture_set_init(
    const FVM_PbjFloatPlan *plan, unsigned int primary,
    const FVM_PbjFilterTextureBinding *bindings, size_t count,
    FVM_PbjFilterTextureSet *out);
```

| Parameter | Meaning |
|---|---|
| plan | Live immutable compiled numerical PBJ plan, not the decoder. |
| primary | Wire index 0..255 of the declared four-channel source overridden by the native filter. |
| bindings | Borrowed contiguous array of additional index/view pairs, in any order. NULL only for count=0. |
| count | Number of additional bindings, 0..255. Each declared nonprimary index must occur exactly once. |
| out | Writable table disjoint from the input array and pixel storage. Receives the complete lookup only on success. |

Each binding's view has packed row-major float cells, exact cell count,
positive width and height in pixels no greater than
[`FVM_PBJ_TEXTURE_MAX_EXTENT`](../include/flashvm/pbj_texture.h#L13), and 1..4 channels matching the plan.
The initializer checks dimensions and multiplication, not cell values.
No primary or undeclared index may be supplied. Finite fetched cells are
checked by the sampler.

## Return values and lifetime

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): complete table, no primary entry.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): missing pointer, out-of-range/duplicate/undeclared
  index, missing secondary binding or invalid view shape.
- [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48): specified primary does not declare four channels.

On failure out is unmodified. On success it borrows views by pointer;
keep the array and cell buffers alive and unchanged throughout use. The
initializer does not allocate, execute ActionScript, poll or block.
Independent initializations are safe with distinct outputs; concurrent
sampling requires stable borrowed memory.

## Example and related functions

The [C90 example](../examples/embedding/pbj_filter_textures/main.c)
declares RGBA primary index 7 and secondary index 2, initializes one
view and assigns [`fvm_pbj_filter_texture_set_sample`](../include/flashvm/pbj_filter_textures.h#L59) to
`FVM_PbjFilterRender.extra`. The rendering service uses the lookup
without duplicating source pixels. See [sampler reference](FVM_PBJ_FILTER_TEXTURE_SET_SAMPLE.md),
[texture sampler](PBJ_TEXTURE.md), [implementation](../src/capi/pbj_filter_textures.c)
and [regression](../tests/pbj_filter_textures.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_filter_texture_set_init` | function | [include/flashvm/pbj_filter_textures.h:42](../include/flashvm/pbj_filter_textures.h#L42) |
| `fvm_pbj_filter_texture_set_sample` | function | [include/flashvm/pbj_filter_textures.h:59](../include/flashvm/pbj_filter_textures.h#L59) |
| `FVM_PBJ_TEXTURE_MAX_EXTENT` | macro / define | [include/flashvm/pbj_texture.h:13](../include/flashvm/pbj_texture.h#L13) |
| `FVM_PbjFilterRender` | struct | [include/flashvm/pbj_filter_render.h:18](../include/flashvm/pbj_filter_render.h#L18) |
| `FVM_PbjFilterTextureBinding` | struct | [include/flashvm/pbj_filter_textures.h:18](../include/flashvm/pbj_filter_textures.h#L18) |
| `FVM_PbjFilterTextureSet` | struct | [include/flashvm/pbj_filter_textures.h:26](../include/flashvm/pbj_filter_textures.h#L26) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
