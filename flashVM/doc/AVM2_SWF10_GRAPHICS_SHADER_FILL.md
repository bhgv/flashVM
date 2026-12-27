# SWF 10: Shader paint for retained Graphics

[Русский](AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md) · [Tutorial](../examples/actionscript/swf10_graphics_shader_fill/README.md) · [C API](FVM_GRAPHICS_CLIP_SHADER_FILL.md)

Unlike [ShaderJob](AVM2_SWF10_SHADER_JOB.md), which writes a rectangular result
to a target, a Shader paint participates in the existing vector path renderer.
A [ShaderFilter](AVM2_SWF10_SHADER_FILTER.md) transforms an existing bitmap;
a fill or line style supplies color before coverage and composition.

## AS3 interfaces

```actionscript
graphics.beginShaderFill(shader:Shader, matrix:Matrix = null):void
graphics.lineShaderStyle(shader:Shader, matrix:Matrix = null):void
new GraphicsShaderFill(shader:Shader = null, matrix:Matrix = null)
```

GraphicsShaderFill implements IGraphicsData and IGraphicsFill. Its typed
read/write properties shader and matrix initially equal the supplied references
(null by default). Constructing or editing the record does not draw. It can be
used in a [Graphics.drawGraphicsData](FVM_GRAPHICS_CLIP_DRAW_DATA.md) list and
as the fill of [GraphicsStroke](AVM2_SWF10_GRAPHICS_STROKE.md). Start a line with
lineStyle before lineShaderStyle. Calling the latter with no active line does not
activate it.

The PBJ output must be RGB or RGBA. ShaderInput bindings must be supplied.
A successful selection copies the program, uniform values and texture binding
identities; changing the input Shader fields or matrix afterward does not change
old geometry's selected paint. Changes to pixels in the *retained* image are
read when the geometry is painted. The managed descriptor retains the image even
after all ActionScript locals disappear. Null or incompatible active Shader,
singular matrix, missing image inputs and wrong output arity are rejected
(ArgumentError 2004 for invalid native arguments, normal AS3 typed coercion
errors for wrong types, IllegalOperationError for unsupported direct plans).
A damaged batch preserves old geometry, position and styles.

## Coordinate and raster model

Matrix maps shader pixels to clip-local pixels. The CPU composes it with the
clip-to-device affine transform. For each destination pixel center, it applies
the inverse to obtain _OutCoord, with row and column cross terms handled by
[fvm_pbj_number_grid_run_affine_range](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md).
The common finite executor evaluates RGB/RGBA, clamps/converts channels, then
the ordinary sampled path renderer applies coverage, color transform and
composition. Image recording holds detached tile bytes; no managed references
are needed during replay.

For a projected clip plane, the existing [inverse projective paint map](FVM_PROJECTIVE_PAINT.md)
maps the device pixel center to clip-local coordinates before the inverse shader
matrix. The [mapped grid C ABI](FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.md)
skips hidden points (including texture reads) and records a separate visibility
mask. Color conversion uses that mask before composition, so additive alpha
cannot reveal a hidden point. The same path handles supported projected stroke
outlines, including non-hinted screen-space lines and hairlines. The private rectangular tile also evaluates visible points outside
the contour, which can consume work or fail a numerical plan even if a point
would not be covered. See the [projective paint and stroke tutorial](../examples/actionscript/swf10_shader_projective/README.md).

## Supported scope and limits

- SWF 10 and later calling profiles; SWF 9 excludes the class and the new methods.
- Finite CPU affine and ordinary projective paint on the native raster surface and BitmapData.draw.
  Destination dimensions at most 4096 per side, existing grid/work/texture
  reservation limits. Fills use clipped path bounds with one-pixel pad;
  positive-width affine strokes currently evaluate the whole destination before clipping; projected outlines use clipped bounds and a one-byte-per-sample mask.
- Only native PBJ operations accepted by the shared numerical plan. Explicit UVT
  mesh shader painting remains unsupported and rejects rather than using incorrect
  UV coordinates. Indexed triangles without UVT use the ordinary local paint
  plane in this profile. Hinted and axis-dependent perspective stroke modes
  outside the existing projected-outline profile are not certified.
- GPU acceleration, original Player GPU color behavior, vector print/export,
  optional bitmap cache preflight, full historical rounding and exact texture
  buffer-length parity remain open. ByteArray/Vector texture admission uses
  current ShaderGrid capacity checks, not a certified exact-length oracle.
  Retained live-pixel behavior is tested in FlashVM but not independently
  certified against original Flash Player.

See [source regression](../examples/actionscript/swf10_graphics_shader_fill/GraphicsShaderFillMovie.as)
and [SWF9 gate](../tests/fixtures/avm2/swf9_spatial_gate/GraphicsShaderGateMovie.as).
Historical API reference: [Graphics](https://doc.neolao.com/as3_langref/flash/display/Graphics.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_number_grid_run_affine_range` | function | [include/flashvm/pbj_number_plan.h:85](../include/flashvm/pbj_number_plan.h#L85) |
<!-- source-links:end -->
