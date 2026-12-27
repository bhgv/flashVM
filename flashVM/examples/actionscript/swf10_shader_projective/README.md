# AS3 tutorial: projective Shader paint and stroke

[Русский](README.ru.md) · [Shader paint guide](../../../doc/AVM2_SWF10_GRAPHICS_SHADER_FILL.md) · [Mapped grid C ABI](../../../doc/FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.md)

A Shader's coordinate plane must follow the shape when Matrix3D and PerspectiveProjection
are attached: the same texture coordinates cannot simply be interpolated across
screen-space bounds. These two source movies reuse the geometry and independent
pixel probes of the existing [projective paint](../swf10_projective_paint/README.md)
and [projective stroke](../swf10_projective_stroke/README.md) regressions.
Their paint is a PBJ nearest sampler built in the constructor instead of native
bitmap/gradient styles.

## Build and run

Prepare the pinned ASC toolchain and raster + native JIT profile as in the
[geometry tutorial](../swf10_geometry/README.md). From the repository root:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_projective_paint_render
cmake --build build-r04 --target flashvm_tests_avm2_graphics_projective_stroke_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --runner build-r04/flashvm_tests_avm2_graphics_projective_paint_render --ruffle ruffle-asc --swf-version 10 flashVM/examples/actionscript/swf10_shader_projective/GraphicsShaderProjectivePaintMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --runner build-r04/flashvm_tests_avm2_graphics_projective_stroke_render --ruffle ruffle-asc --swf-version 10 flashVM/examples/actionscript/swf10_shader_projective/GraphicsShaderProjectiveStrokeMovie.as
```

The two runners check direct Stage rasterization, detached replay after GC,
nonidentity host views and pixel probes in interpreter/native JIT, both ASC
optimization settings. A failed result or pixel mismatch fails the run.

## Walkthrough

1. In [paint movie](GraphicsShaderProjectivePaintMovie.as), `shaderFromBitmap`
   constructs PBJ version/declarations/one SAMPLE_NEAREST, then binds the RGBA
   image. The transposed 2 × 4 texture and nonsymmetric Matrix produce four
   local color regions in a projected path with a hole and a mask.
2. A two-color Shader samples a second projective shape built from indexed triangles without UVT; a ColorMatrixFilter
   swaps its channels. The same geometry crosses the near plane with a constant
   partly transparent texture converted to opaque orange by additive color/alpha, and an entirely hidden clip must not appear even with additive alpha.
3. In [stroke movie](GraphicsShaderProjectiveStrokeMovie.as) choose direct
   lineShaderStyle and nested GraphicsShaderFill in GraphicsStroke.
   Modify the record after submission; the old style must stay intact.
   A near-plane crossing, non-shader styles and Shader screen-space/hairline strokes
   exercise adjacent paths.
4. FlashVM maps each visible device pixel center through the common inverse
   map and the shader matrix; hidden samples set a zero mask so alpha offsets
   cannot reveal them. The detached recorder stores the finished tile.

See [paint trace](GraphicsShaderProjectivePaintMovie.trace.txt),
[stroke trace](GraphicsShaderProjectiveStrokeMovie.trace.txt), and native
[pixel probes](../../../tests/avm2_graphics_projective_paint_render.cpp) /
[stroke probes](../../../tests/avm2_graphics_projective_stroke_render.cpp).

Explicit mesh UVT, axis-dependent or hinted perspective strokes outside the
existing projected-outline profile, GPU and historical behavior remain open.
