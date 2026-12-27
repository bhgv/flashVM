# AS3 tutorial: retained Shader fills and strokes

[Русский](README.ru.md) · [Source](GraphicsShaderFillMovie.as) · [Guide](../../../doc/AVM2_SWF10_GRAPHICS_SHADER_FILL.md)

This movie builds PBJ instructions in ActionScript, draws native paths, and
reads actual pixels with BitmapData. Unlike ShaderJob, the shader is used
only as a paint; geometry provides coverage. Build a raster+JIT profile
and prepare pinned ASC as in the [geometry tutorial](../swf10_geometry/README.md).

From the repository root:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --ticks 2 --swf-version 10 flashVM/examples/actionscript/swf10_graphics_shader_fill/GraphicsShaderFillMovie.as
```

The runner compiles with and without ASC optimization and checks each movie
once in the interpreter and once using native JIT. The second tick tests
retention through collection. No SWF or PBJ binary is committed.

## Walkthrough

1. Build a coordinate program with float2 _OutCoord and RGB output. The emitted
   colors depend on x/y and a uniform blue value. Identity and a transposing
   Matrix make it possible to distinguish column and row increments.
2. Select beginShaderFill, draw a rectangle and endFill. The next BitmapData.draw
   samples its covered device pixels. A second draw adds a non-unit world scale.
   Outside the rectangle the pixel stays transparent.
3. Build GraphicsShaderFill, GraphicsPath and GraphicsEndFill in a typed data
   vector. Verify the record's identities, then publish. Changing the original
   uniform/matrix does not change retained paint. Try a singular matrix, one-channel
   result and explicit UVT mesh; error paths preserve prior geometry/paint.
4. Use lineStyle then lineShaderStyle, and a GraphicsStroke with Shader fill.
   Compare covered and uncovered pixels. Select solid paint to replace it;
   a malformed batch must leave it unchanged.
5. The second program reads a 2 × 2 BitmapData through ShaderInput. Rebind the
   original Shader to another image and change a pixel in the old image.
   The retained style samples the old image with the new pixel, even after GC.
   Missing input is rejected before publication.

The full expected trace is [here](GraphicsShaderFillMovie.trace.txt).
Key lines: `transpose ff206040 ff602040 0`, `stroke ff9f6080 0`,
`image ffff0000 ff00ff00`, `gc ffff0000 ff00ff00`.
These are ARGB values, not an external historical Player oracle.

| API | Purpose |
|---|---|
| [GraphicsShaderFill, beginShaderFill, lineShaderStyle](../../../doc/AVM2_SWF10_GRAPHICS_SHADER_FILL.md) | Capture finite CPU paint; live record references do not themselves draw. |
| [GraphicsStroke](../../../doc/AVM2_SWF10_GRAPHICS_STROKE.md) | Reusable line geometry/style. |
| [Graphics.drawGraphicsData](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.md) | Transactional ordered list. |
| [ShaderJob input/plan guide](../../../doc/AVM2_SWF10_SHADER_JOB.md) | Textures and numerical parameters. |
| [Affine grid C API](../../../doc/FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md) | Common device→shader sample coordinate mapping. |

No manual freeing of managed records is necessary; call BitmapData.dispose
only when the retained paint no longer needs those pixels. GPU, perspective
and explicit UVT shader painting are outside this profile.
