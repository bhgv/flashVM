# Record and replay a native PBJ layer

[Русский](README.ru.md) · [Native layer guide](../../../doc/PBJ_SHADER_LAYER.md) · [Public C filter API](../../../doc/FVM_PBJ_FILTER_RENDER_RGBA8.md)

## Build

Enable an AGG or Cairo raster backend and the embedding examples in the
usual FlashVM build. Build and run target
`flashvm_examples_embedding_pbj_shader_layer_main`. A build without a raster
backend explicitly skips the example (exit 77). The example is C++98 and
uses the current internal recording interface without creating a VM.

## Walkthrough

- [main.cpp](main.cpp) constructs an original PBJ shader: sample the primary
  RGBA image with nearest sampling, then load 1 into output alpha. The two
  adjacent input cells hold _OutCoord for the grid. The recorded copy
  names source texture index 7.
- The right extension is two pixels. Create a 4 × 1 native viewport
  and a one-pixel red path in x = -1…0, entirely outside it.
- [`fvm_movie_raster_effect`](../../../src/render/movie_raster.hpp#L100) transfers the filter command into the
  detached parent recording and returns its child recording; write the
  rectangle into that child. The filter service
  [fvm_pbj_filter_render_rgba8](../../../doc/FVM_PBJ_FILTER_RENDER_RGBA8.md)
  receives the fully rendered source and computes the signed grid.
- Replay into the host's RGBA array. Inside the extra two pixels, the
  source is zero but the shader forces opaque alpha. The original source's
  color stays outside the viewport. The last two pixels stay transparent.
- Destroy the original path and the parent recording; the latter owns
  its child. Check the replay status before reading the destination.

Expected output:

```text
0 0 0 255
0 0 0 255
0 0 0 0
0 0 0 0
```

Set the right extension to 1 to obtain just one visible black pixel.
The internal [regression](../../../tests/display_shader_filter.cpp) verifies
the full-source tile, negative extents, budget refusal, and cache invalidation.
The example deliberately targets the native renderer; managed ShaderFilter
assignment is not yet available.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_movie_raster_effect` | function | [src/render/movie_raster.hpp:100](../../../src/render/movie_raster.hpp#L100) |
| `fvm_pbj_filter_render_rgba8` | function | [include/flashvm/pbj_filter_render.h:60](../../../include/flashvm/pbj_filter_render.h#L60) |
<!-- source-links:end -->
