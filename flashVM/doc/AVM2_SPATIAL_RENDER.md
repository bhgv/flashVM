# SWF10: projective solid, bitmap, gradient and mesh rendering

**0.3056.** [CTest](../cmake/tests/NativeAs3.cmake) runs the mesh, [paint](../tests/fixtures/avm2/graphics_projective_paint/GraphicsProjectivePaintMovie.as) and [stroke](../tests/fixtures/avm2/graphics_projective_stroke/GraphicsProjectiveStrokeMovie.as) pixel checks for each SWF version from 10 to 43. Run `ctest -R avm2_graphics_projective_` in a native test build. Each scene is compiled both with and without optimization and the raster runner compares both execution modes. This exercises the same three authored scenes across versions. It does not establish support for all APIs in those releases.

[MeshCamera](../examples/actionscript/swf10_projective_mesh/MeshCamera.as) uses Matrix3D, UVT, a mask and a bitmap changed after submission. The [pixel test](../tests/avm2_graphics_projective_mesh_render.cpp) checks 14 points at two view transforms on both live and detached surfaces after GC. The native compiler runs both optimization modes in interpreter and JIT. The [independent ASC source](../tests/fixtures/avm2/graphics_projective_mesh/GraphicsProjectiveMeshMovie.as) remains available separately.

[Русский](AVM2_SPATIAL_RENDER.ru.md) · [AS3 tutorial](../examples/actionscript/swf10_spatial_render/README.md) · [C89 tutorial](../examples/embedding/scene3d_path_device/README.md)

## Normal Stage

When a node or ancestor has a Matrix3D, snapshot world/camera through [fvm_scene3d_clip_projection_state](../include/flashvm/scene3d.h#L348). Ordinary 2D chains keep the original affine path. Apply the host transform to numerators before division and clipping. The common [C ABI](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md) builds a device-space fill path; contour winding and fill rule are retained.

[Snapshot and projection](../src/standard/movieclip_spatial_render.inc#L22) · [Feed path to raster](../src/standard/movieclip_spatial_render.inc#L65) · [Common render](../src/standard/movieclip_clip_renderer.inc#L8) · [Paints](../src/standard/movieclip_vector_paints.inc) · [Viewport](../src/standard/movieclip_viewport_render.inc).

Solid filled paths, geometric masks, scrollRect and an opaque rectangular node background use this projection with the original painter order. Direct surfaces and detached recordings use the same path; JIT does not require separate rendering logic. Device tolerance is 0.125 and depth threshold 1e-6, an implementation policy rather than verified Flash Player near-plane equivalence.

Explicit bitmap UV and UVT triangles use the common [projected mesh C ABI](FVM_GRAPHICS_MESH_PROJECT_DEVICE.md) with positive-depth/viewport clipping and reciprocal-depth texture interpolation. The normal Stage and detached recording share this projected geometry. [Pixel fixture](../tests/fixtures/avm2/graphics_projective_mesh/GraphicsProjectiveMeshMovie.as).

Ordinary bitmap/gradient contours use the bounded [inverse projective paint C ABI](FVM_PROJECTIVE_PAINT.md) with the same projected coverage path. Local paint matrices retain their meaning. Detached tile replay copies the map and inverts the tile origin.

Positive normal-width strokes without pixel hinting expand into a [coverage union](FVM_PATH_STROKE_OUTLINE.md) before projection, then use solid, bitmap or gradient fill composition.

## BitmapData.draw

AVM2 draws the source subtree without the root's authored pose or external ancestors. The [subtree projection C API](FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.md) prepares each descendant; root and flat descendants retain the regular affine path. Its local cameras determine projection, and the draw Matrix is applied as a device transform after perspective. Destination clipRect, color composition and transactional scratch surface remain in the [draw path](BITMAP_DRAW.md). The same backend is reached from interpreted and JIT native calls. A source detached from Stage still draws its retained descendants; removal checks stop before the drawing root. AVM1 and internal legacy drawing retain their former behavior.

See the [AS3 tutorial](../examples/actionscript/swf10_spatial_bitmap_draw/README.md) and [fixture](../tests/fixtures/avm2/swf10/SpatialBitmapDrawMovie.as). This is an implementation policy; a reference-player camera comparison remains necessary.

When a script mask belongs to the drawing subtree, the target and mask share the source projection basis; the mask's affine parent path is also composed without inverting the root. Reciprocal mask visibility is scoped to the retained subtree even when its source is removed from Stage. External mask mappings and alpha-coverage mask groups still have the legacy limitations. See [mask tutorial](../examples/actionscript/swf10_spatial_bitmap_mask/README.md).

## Limitations

- Not Stage3D: no z buffer, AGAL or programmable shaders.
- Axis-dependent or hinted strokes, text, external script-mask groups in draw and some special render paths remain affine; full mixed-scene visual compatibility is not asserted.
- Spatial Scale9 deformation is not applied; dimensionless path sink capture returns UNSUPPORTED for a spatial node.
- Edge effects, spatial drag, special button states, mixed Loader versions and full clipping equivalence need separate tests.
- Curves are approximated by straight segments before clipping; very small features may disappear.

[Native pixel runner](../tests/avm2_scene3d_render.cpp) · [SWF10 fixture](../tests/fixtures/avm2/spatial_render/SpatialRenderMovie.as) · [Spatial input](AVM2_SPATIAL_INPUT.md).

Screen-width none and hairline without pixelHinting use [open centerline projection](FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.md) followed by screen-space coverage expansion.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_scene3d_clip_projection_state` | function | [include/flashvm/scene3d.h:348](../include/flashvm/scene3d.h#L348) |
<!-- source-links:end -->
