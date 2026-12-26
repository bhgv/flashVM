# SWF 10–24 progress

[Русский](SWF13_3D_PROGRESS.ru.md) · [Roadmap R01–R25](SWF13_3D_ROADMAP.md)

## 0.2530 — R07 · Transactional append into live GraphicsPath vectors

[Shared native append and validation C ABI](FVM_GRAPHICS_PATH_VECTOR_APPEND.md) validates one selector by the same rules as the full decoder and appends the command plus numeric operands to rooted, exact same-context Vector.&lt;int&gt; and Vector.&lt;Number&gt;. Both buffers reserve before logical publication; the existing elements and lengths are preserved on failure. The common VM work counter and native size caps apply; ignored wide coordinates are copied, not interpreted. No AS3 class is admitted yet.

[Native regression](../tests/avm2_graphics_path_vector.cpp) verifies invalid selectors, types, ownership, operand count, version, fixed vectors, size caps, between-buffer work failure and GC; [internal C++98 tutorial](../examples/embedding/graphics_path_vector/README.md) shows copy and decode after GC.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_path_vector flashvm_examples_embedding_graphics_path_vector_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_path_vector|flashvm_examples_embedding_graphics_path_vector_main) — R07 · Graphics selector class tokens and versioned definitions

[Native option classes](AVM2_SWF10_GRAPHICS_OPTIONS.md): GraphicsPathCommand, GraphicsPathWinding, TriangleCulling from SWF 10. The shared option table uses the C ABI path selector values; constants are own non-enumerable fixed members. Native class tokens support direct and reflective name resolution, immutable constants, and use by the existing drawPath/drawTriangles bridges. The shared SWF-level gate now covers both static ABC admission and reflective definitions for the SWF 10 vector, geometry and Graphics option classes.

[SWF 10 fixture](../tests/fixtures/avm2/graphics_options/GraphicsOptionsMovie.as), [dynamic SWF 9 gate](../tests/fixtures/avm2/graphics_options_gate/GraphicsOptionsGateMovie.as), [static SWF 9 gate](../tests/fixtures/avm2/graphics_options_static_gate/GraphicsOptionsStaticGateMovie.as), [AS3 tutorial](../examples/actionscript/swf10_graphics_options/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_options_admission flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/graphics_options/GraphicsOptionsMovie.as
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51896134908), Linux x86-64 and ARM64, per architecture: 11 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 452 broad (431 passed, 21 skipped), 274 raster/geometry (273 passed, one real SWF runner separately exercised), 19 C ABI/tutorial and two headless minimal checks. 111 successful real-movie interpreter/JIT pairs (97 timeline, 6 input, 4 spatial raster, 4 Graphics path/triangle raster, including repeated examples); two SWF 9 static option-admission pairs and two SWF 13 pairs explicitly rejected before trace. Dynamic SWF 9 reflective rejection and the SWF 10 option fixture exercised both engines and two independent compiler settings.

No SWF 13 CUBIC_CURVE_TO class constant or playback admission yet. Typed instances of these option classes and complete historical class reflection/constructor behavior, GraphicsPath/GraphicsTrianglePath and IGraphicsData objects, perspective textured geometry and mixed Loader admission remain open.

## 0.2528 — R07 · Retained Graphics.drawTriangles

[AS3 drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.md) is admitted from SWF 10 using one native method table and [shared C ABI](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.md) for both execution modes and hosts. Typed vertices, indices and UV/UVT are checked and copied against VM work limits; culling occurs in local geometry, empty indices draw nothing, invalid input does not publish partially. Native retained parts store a flattened numeric mesh and a silhouette outline, keep the current bitmap live, reconstruct the affine device mesh without re-culling, and use the same raster for direct and detached output.

[Real SWF 10 fixture](../tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as), [SWF 9 reflection gate](../tests/fixtures/avm2/graphics_triangles_gate/GraphicsTrianglesGateMovie.as), [direct/recorded pixel runner](../tests/avm2_graphics_triangles_render.cpp), [AS3 tutorial](../examples/actionscript/swf10_graphics_triangles/README.md), [C89 retained tutorial](../examples/embedding/graphics_triangles/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_triangles_render flashvm_examples_embedding_graphics_triangles_main
ctest --test-dir build-r04 -R '^flashvm_examples_embedding_graphics_triangles_main$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_triangles_render flashVM/tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51894987673), on Linux x86-64 and ARM64, per architecture: 11 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 451 broad (431 passed, 20 skipped), 274 raster/geometry (273 passed, one real SWF runner separately exercised), 19 C ABI/tutorial and two headless minimal checks. 103 successful real-movie interpreter/JIT pairs (89 timeline incl. two repeated tutorial pairs, 6 input, 4 spatial raster, 4 GraphicsPath/Triangles raster); two SWF 13 pairs explicitly rejected. Actual SWF 10 triangle pixels match 10 independent probes at two host views and direct/recorded RGBA after GC; both compiler settings give five native JIT entries, zero fallback. Actual SWF 9 excludes the method. The [short gate](https://github.com/bhgv/flashVM/actions/runs/51894696326) also succeeded. C89 tutorial prints both 1 1, culled 0 1, preserved 1 in graphics and minimal builds.

Remaining: GraphicsPath/GraphicsTrianglePath and IGraphicsData, class constants, AA, explicit gradient UV, world perspective textured triangles, exact coverage/overlap semantics with vector sink and masks/filters, mixed Loader and historical input error oracle. Solid perspective/sink and bitmap/gradient without UV use an outline fallback. This is display-list Graphics, not Stage3D; playback admission remains SWF 10.

## 0.2527 — R07 · Affine copy and detached mesh replay

[Affine C ABI](FVM_GRAPHICS_MESH_COPY_AFFINE.md) copies transformed geometry while retaining UVT, indices and original surviving order; local culling is not reapplied after reflection. [Detached recording C entry](FVM_MOVIE_RASTER_MESH.md) owns the mesh and copied texture, counts it against the existing recording budget and uses the same native mesh raster during replay, including cropped/tile-local integer origin. Outlines serve bounds/measurement only; a mesh declines the existing outline-only cache key and solid-only preview.

[Numeric and detached pixel test](../tests/avm2_graphics_mesh_record.cpp), [C89 affine tutorial](../examples/embedding/graphics_mesh_transform/README.md), [C++98 recording tutorial](../examples/embedding/graphics_mesh_record/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh_record flashvm_examples_embedding_graphics_mesh_transform_main flashvm_examples_embedding_graphics_mesh_record_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_mesh_record|flashvm_examples_embedding_graphics_mesh_(transform|record)_main)$' -V
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51894173691) succeeded on Linux x86-64 and ARM64: 11 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 450 broad (431 passed, 19 skipped), 274 raster/geometry (273 passed, one real SWF runner separately exercised), 18 C ABI/tutorial checks per architecture. 95 real movie interpreter/JIT pairs (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath rendering) completed; two SWF 13 pairs still explicitly rejected. [Separate graphics/minimal gate](https://github.com/bhgv/flashVM/actions/runs/51893582847) also passed. Affine C89 example reports area -16 and sample 0.25/0.25; C++98 example reports detached red/green after releasing sources. Native recording verifies direct/replay equality, mirrored UV, UVT, crop offset and invalid admission.

No retained AS3 mesh or drawTriangles is published by this slice. No perspective world mesh projection, AA, Stage3D, GPU, cache-key or exact historical malformed-input oracle. Copy budget is checked on capture; clipped work and graphics availability are checked on replay. The existing recording's normal clear/error semantics are unchanged. Earlier R06/R07 outstanding work remains open.

## 0.2526 — R07 · Reference UV/UVT triangle raster

[Mesh raster C ABI](FVM_GRAPHICS_MESH_DRAW.md) uses pixel-center top-left coverage for both orientations and the existing texture sampler and straight RGBA compositor. Optional normalized UV/UVT, wrapping, edge extension, nearest and alpha-aware bilinear filtering, channel multiply/add. Preflight bounded clipped work; publish only active bytes after the complete draw, preserving stride padding and aliasing semantics.

[Pixel regression](../tests/avm2_graphics_mesh_draw.cpp), [C89 texture tutorial](../examples/embedding/graphics_mesh_draw/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh_draw flashvm_examples_embedding_graphics_mesh_draw_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_mesh_draw|flashvm_examples_embedding_graphics_mesh_draw_main)$' -V
```

Acceptance: [GitHub Actions 51892654992](https://github.com/bhgv/flashVM/actions/runs/51892654992) and [graphics/minimal gates 51892363046](https://github.com/bhgv/flashVM/actions/runs/51892363046), Linux x86-64 and ARM64. Per architecture, player-images: 10 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform/color/C, 449 broad SWF/AVM2/worker (430 passed, 19 explicitly skipped, 0 failed), 274 raster/path/mask/viewport (273 passed, one source-built runner skipped in CTest and executed separately) and 16 C ABI/tutorial checks. 95 interpreter/JIT pairs (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath raster); two SWF 13 admission rejection pairs, not playback. Analytic mesh checks: two opposite-winding triangles with shared diagonal, overlap alpha, atomic work limit, padding, affine UV quadrants, UVT, aliased texture, negative clipping, repeat, alpha-aware filtering and invalid style/UV. C89 tutorial prints quad red green blue yellow; budget 31 preserves 16 pixels. Separate minimal profile passes no-graphics validation and unchanged surface check. Relative links and line anchors checked in 12 changed reference/tutorial pages. Skips are not counted as passes.

This is a device-space reference C ABI, not retained AS3 drawTriangles or Stage3D; no world projection, gradient, stroke, mask integration or edge AA. No-graphics returns UNSUPPORTED after validation. Near-degenerate coverage and historical error behavior are not certified. Earlier open R06 and R07 gates remain open.

## 0.2525 — R07 · Numeric triangle mesh and UVT

[Mesh C ABI](FVM_GRAPHICS_MESH_BUILD.md) copies bounded indexed or consecutive triangles with optional normalized UV/UVT, validates every input before publication and preserves order of surviving source triangles. [Sample C ABI](FVM_GRAPHICS_MESH_SAMPLE.md) checks inclusive coverage and calculates affine UV or perspective-correct UVT; [outline C ABI](FVM_GRAPHICS_MESH_OUTLINE.md) returns equally oriented contours for a nonzero solid union. These functions are context/backend independent and intended for the shared native bridge.

[Numeric test](../tests/avm2_graphics_mesh.cpp), [C89 tutorial](../examples/embedding/graphics_mesh/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_graphics_mesh$' -V
```

Acceptance: [GitHub Actions 51891623100](https://github.com/bhgv/flashVM/actions/runs/51891623100), Linux x86-64 and ARM64, player-images. Per architecture: 9 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform/color/C, 448 broad SWF/AVM2/worker (429 passed, 19 explicitly skipped, 0 failed), 274 raster/path/mask/viewport (273 passed, one source-built runner skipped in CTest and executed separately) and 15 C ABI/tutorial checks. 95 interpreter/JIT pairs (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath raster); two SWF 13 admission rejection pairs, not playback. Each GraphicsPath JIT pixel run had 6 native entries. Mesh grid oracle tests 338 sample points across both orientations; C89 tutorial prints triangles 2, second area -100, uvt 0.190476 0.571429 2.100000, union 1 1, culled 1. Checked relative links and line anchors in 10 changed reference/tutorial pages. Skips are not counted as passes.

This slice does not publish AS3 drawTriangles, GraphicsTrianglePath, IGraphicsData or textured rasterization. Positive T, exact counts, coordinate bounds and degenerate handling are numeric safety policies; historical malformed-stream behavior and exact near-degenerate predicates remain open. R06 perspective strokes/bitmap/gradient/text, Stage3D and earlier outstanding gates remain open.

## 0.2524 — R07 · Typed Graphics path and winding

[Numeric C ABI](FVM_GRAPHICS_PATH_BUILD.md), [retained C ABI](FVM_GRAPHICS_CLIP_DRAW_PATH.md), [AS3 method and reflection](AVM2_GRAPHICS_DRAWPATH.md). Decode and copy typed paths through the existing retained pen, use the same method table for call and reflection, preserve the cursor on malformed input. SWF 10 drawPath uses evenOdd or nonZero; SWF 13 cubic selector and pen have a C ABI path, but actual SWF 13 playback remains beyond the current admission ceiling.

[Numeric test](../tests/avm2_graphics_path.cpp), [pixel test](../tests/avm2_graphics_path_render.cpp), [AS3 tutorial](../examples/actionscript/swf10_graphics_path/README.md), [C89 tutorial](../examples/embedding/graphics_path/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_path flashvm_tests_avm2_graphics_path_render
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_graphics_path$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_graphics_path_render flashVM/tests/fixtures/avm2/graphics_path/GraphicsPathMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_graphics_path_render --expect-unsupported --swf-version 13 \
  flashVM/tests/fixtures/avm2/graphics_path_cubic/GraphicsPathCubicMovie.as
```

Acceptance: [GitHub Actions 51890691755](https://github.com/bhgv/flashVM/actions/runs/51890691755), Linux x86-64 and ARM64, player-images. Per architecture: 8 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform/color/C, 447 broad SWF/AVM2/worker tests (428 passed, 19 explicitly skipped, 0 failed), 274 raster/path/mask/viewport (273 passed, one source-built runner skipped in CTest and executed separately) and 14 C ABI/tutorial checks. 95 pairs interpreter/JIT (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath raster); two independent compilations of the real SWF 13 movie rejected in both modes with UNSUPPORTED, not playback. Each GraphicsPath JIT pixel run had 6 native entries and zero fallback. Twelve analytic pixel probes for two device views, full direct vs detached RGBA equality after GC. C89 tutorial prints commands 10, evenOdd 1 0, nonZero 1 1, preserved 1, cubic 1 0 1 0. Checked 12 reference and tutorial pages, source anchors, historical tail. Skips are not counted as passes.

Separate retained parts across calls, GraphicsPathCommand/GraphicsPathWinding class tokens, GraphicsPath and IGraphicsData objects, drawGraphicsData, drawTriangles, UVT, mixed Loader and historical error oracle remain open. R06 perspective strokes/bitmap/gradient/text and Stage3D remain open. SWF 13 fixture checks admission rejection until R11; do not count as playback.

## 0.2523 — R06 · Actual perspective solid-fill raster

The [device projection C ABI](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md) moves the host affine into homogeneous numerators before division. [Rendering](AVM2_SPATIAL_RENDER.md) snapshots world/camera per node and uses the same numeric path for direct raster, detached recording, geometric mask, scrollRect and background. Flat chains retain the previous route; the affine preview cache is not used for a spatial fill.

[Pixel test](../tests/avm2_scene3d_render.cpp), [SWF10 fixture](../tests/fixtures/avm2/spatial_render/SpatialRenderMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_render/README.md), [C89 tutorial](../examples/embedding/scene3d_path_device/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_render flashVM/tests/fixtures/avm2/spatial_render/SpatialRenderMovie.as
```

Acceptance: [GitHub Actions 51888932145](https://github.com/bhgv/flashVM/actions/runs/51888932145), Linux x86-64 and ARM64, player-images. Per architecture: 7 early geometry, 43 focused AVM2, 6 legacy Transform/color/C tests, 445 SWF/AVM2/worker tests (427 passed, 18 explicitly skipped with code 77, 0 failed), 272 raster/path/mask/viewport and 13 C ABI/tutorial tests. 89 interpreter/JIT pairs (79 timeline, 6 input, 4 raster); every JIT raster run had 14 native entries without fallback. 14 analytic pixel probes for two host views and full RGBA equality of direct and recorded surfaces cover tilt, curve, eye crossing, hidden plane, mask, scrollRect, opaque background and flat sibling. C89 tutorial checked 6 vertices, bounds 10.000 8.000 13.000 14.000 and hit 1. Checked 26 reference/tutorial pages, history and commands. Skips are not counted as passes.

Perspective strokes, textures, gradients, text, BitmapData.draw, spatial Scale9, drag, special button state, mixed Loader and Stage3D/AGAL remain open. Dimensionless path sink capture returns UNSUPPORTED for a spatial node.

## 0.2522 — R06 · Projective fill geometry

The [C ABI](FVM_SCENE3D_PROJECT_FILL_PATH.md) accepts local paths with straight, quadratic and cubic segments, clips before perspective division and returns an independently owned Stage path. Adaptive de Casteljau subdivision is bounded by tolerance and work. The caller retains the fill rule; errors leave the input path and output slot unchanged.

[Regression](../tests/avm2_scene3d_path.cpp), [C89 tutorial](../examples/embedding/scene3d_path/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_path
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_path$' -V
```

Acceptance: [GitHub Actions 51887535883](https://github.com/bhgv/flashVM/actions/runs/51887535883), Linux x86-64 and ARM64, player-images profile. Per architecture: independent 851-point rectangle and 2004-sample reflected Bezier oracles plus eye-crossing curves, winding, budget and failure atomicity. 7 early geometry, 43 focused AVM2, 6 legacy Transform/color/C tests, 444 SWF/AVM2/worker tests (427 passed, 17 skipped with code 77, 0 failed), 272 raster/path/mask/viewport and 12 C ABI/tutorial tests. 85 interpreter/JIT pairs (79 timeline, 6 input); checked 13- and 1444-line numeric traces and 6 changed reference/tutorial pages. Tutorial checked 6 vertices, bounds 1.500 -1.000 3.000 1.000 and hit 1.

This is numeric fill geometry, not yet integrated display-list perspective rendering, textures, strokes or Stage3D.

## 0.2521 — R06 · Actual spatial AVM2 pointer input

The [own shape C ABI](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) and [local pointer C ABI](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md) reuse common numeric and geometric operations. [AS3 target selection](AVM2_SPATIAL_INPUT.md) admits spatial paths, masks, ancestor viewports and hitArea in painter order. MouseEvent.localX/Y and SWF10+ mouseX/Y account for camera; getObjectsUnderPoint uses the same geometry. Flat chains, SWF9 old properties and AVM1 route are retained. For flat input, also fix ancestor viewport admission without a sibling mask.

[Native regression](../tests/avm2_scene3d_hit.cpp), [actual input runner](../tests/avm2_scene3d_input.cpp), [SWF10 AS3](../tests/fixtures/avm2/spatial_input/SpatialInputMovie.as), [SWF9 AS3](../tests/fixtures/avm2/spatial_input/FlatInputMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_input/README.md), [C89 tutorial](../examples/embedding/scene3d_input/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_hit flashvm_tests_avm2_scene3d_input
ctest --test-dir build-r04 -V -R '^flashvm_tests_avm2_scene3d_hit$'
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_input flashVM/tests/fixtures/avm2/spatial_input/SpatialInputMovie.as \
  flashVM/examples/actionscript/swf10_spatial_input/SpatialInputTutorial.as
```

Acceptance: [GitHub Actions 51887049257](https://github.com/bhgv/flashVM/actions/runs/51887049257), Linux x86-64 and ARM64, player-images profile. Per architecture: 6 early geometry, 42 focused AVM2, 6 legacy Transform/color/C tests, 443 SWF/AVM2/worker tests (426 passed, 17 skipped with code 77, 0 failed), 271 raster/path/mask/viewport and 11 C ABI/tutorial tests. 79 interpreter/JIT timeline pairs and 6 actual SWF10/SWF9 input/tutorial pairs (both ASC variants); JIT had 25–28 native entries for each input test with no interpreter fallback. Independent displayobject_z (13 lines) and perspective_projection (1444 lines) traces matched within 1e-6. Checked 26 changed reference/tutorial pages, history and commands. Skipped external fixtures are not counted as passed.

Perspective rendering, spatial drag, special button state, exact bitmap/text picking, Scale9, screen-dependent strokes and mixed Loader versions remain open. Testing uses actual native host events, not physical devices.

## 0.2520 — R06 · Homogeneous rectangle clipping

The [numeric C ABI](FVM_SCENE3D_CLIP_RECT.md) clips a local z=0 rectangle before perspective division against positive depth W+Z/focal and four Stage edges. Returns up to nine vertices with local_x/y, stage_x/y and depth. Preserves local winding, accepts degenerate/empty geometry, and needs no allocation or context. Numerically unsafe results preserve out. This prepares a shared rendering API without changing original point queries or the rasterizer.

[Native regression](../tests/avm2_scene3d_clip_rect.cpp), [C89 tutorial](../examples/embedding/scene3d_clip_rect/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_clip_rect
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_clip_rect$' -V
```

**Acceptance:** [GitHub Actions 51885077919](https://github.com/bhgv/flashVM/actions/runs/51885077919) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 6 early numeric/C ABI checks, 42 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 442 broad AVM2/SWF/worker/channel/mutex tests (426 passed, 16 skipped by profile, 0 failed), 271 shape/path/mask/viewport/stroke/raster tests (all passed) and 10 C ABI and embedding tutorial checks. The new native clipping regression checks a 2491-point independent membership grid, the nine-vertex maximum, near-eye/viewport intersections, degenerate/empty output and failure-atomic validation. The C89 tutorial prints six vertices and Stage bounds (1.500, -1.000, 3.000, 1.000). All 79 interpreter/JIT pairs passed; every JIT run had nonzero native entries. Original Copy2D/Copy3D 13 lines and full perspective_projection 1444 lines, both ASC settings and engines, finite tolerance 1e-6. Relative links and line anchors checked in 8 changed reference/tutorial pages. Hardware rendering and other profiles are not certified.

The API is not yet wired into drawing, arbitrary target bounds, masks or actual input. The caller selects the eye threshold; equivalence to the Adobe Player eye boundary is not certified.

## 0.2519 — R06 · Projected Stage bounds

The [shared C ABI](FVM_SCENE3D_CLIP_STAGE_BOUNDS.md) projects local envelopes of the clip and each spatial descendant separately. The [forward numeric rectangle bound](FVM_SCENE3D_PROJECT_BOUNDS.md) accepts visible edge-on planes. SWF10+ [getBounds(stage), getRect(stage), hitTestPoint(false) and hitTestObject](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md) use the common host/interpreter/JIT implementation. Flat chains, SWF9 and AVM1 retain their former path. Empty/hidden geometry publishes zeros, eye crossing is an error, and failed C ABI calls preserve outputs.

[Native regression](../tests/avm2_scene3d_bounds.cpp), [AS3 test](../tests/fixtures/avm2/swf10/SpatialBoundsMovie.as), [C89 tutorial](../examples/embedding/scene3d_bounds/README.md), [AS3 tutorial](../examples/actionscript/swf10_spatial_bounds/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_bounds flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_bounds$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialBoundsMovie.as \
  flashVM/examples/actionscript/swf10_spatial_bounds/SpatialBoundsTutorial.as
```

**Acceptance:** [GitHub Actions 51884270588](https://github.com/bhgv/flashVM/actions/runs/51884270588) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 5 early numeric/C ABI checks, 41 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 441 broad AVM2/SWF/worker/channel/mutex tests (425 passed, 16 skipped by profile, 0 failed), 271 shape/path/mask/viewport/stroke/raster tests (all passed) and 9 C ABI and embedding tutorial checks. 79 interpreter/JIT pairs, every JIT run had nonzero native entries. Original Copy2D/Copy3D 13 lines and full perspective_projection 1444 lines, both ASC settings and engines, finite tolerance 1e-6. New C89 tutorial prints projected (160.000, 210.000, 210.000, 260.000) and flat (220.000, 270.000, 320.000, 370.000) edges. Relative links and line anchors checked in 28 changed reference/tutorial pages. Hardware rendering and other profiles are not certified.

Curve and stroke local rectangles give conservative envelopes, not exact raster bounds. Arbitrary target spaces, eye/viewport clipping, Scale9, screen-dependent strokes, masks for exact visible bounds, rasterization and input remain open.

## 0.2518 — R06 · Spatial shape point admission

[hitTestPoint(x,y,true)](AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) in SWF 10+ calls a [shared C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.md). Each spatial node is tested in its own local plane; keep the former 2D path, SWF9 and AVM1. Fills, ordinary positive-width strokes, mask admission and scrollRect share the projection. A hidden local plane does not preclude independently transformed descendants. The C ABI preserves output on errors. Complex functions are shared by interpreter, JIT and host.

[Native regression](../tests/avm2_scene3d_hit.cpp), [AS3 fixture](../tests/fixtures/avm2/swf10/SpatialShapeMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_hit/README.md), [C89 tutorial](../examples/embedding/scene3d_hit/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_hit flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_hit$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialShapeMovie.as \
  flashVM/examples/actionscript/swf10_spatial_hit/SpatialHitTutorial.as
```

**Acceptance:** [GitHub Actions 51883052663](https://github.com/bhgv/flashVM/actions/runs/51883052663) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 4 early numeric/C ABI checks, 40 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 440 broad AVM2/SWF/worker/channel/mutex tests (424 passed, 16 skipped by profile, 0 failed), 271 shape/path/mask/viewport/stroke/raster tests (all passed) and 8 C ABI and embedding tutorial checks. 74 ASC compilations and 75 interpreter/JIT pairs, every JIT run had nonzero native entries. Original Copy2D/Copy3D 13 lines and full perspective_projection 1444 lines, both ASC settings and engines, finite tolerance 1e-6. Links and anchors checked in 22 reference/tutorial pages; corrected older line anchors for frame blocks, initializers, scene controls and stroke styles. Hardware rendering and other profiles are not certified.

Hairline, pixelHinting and non-normal strokes temporarily retain affine testing. shapeFlag=false, hitTestObject, spatial Scale9, object bounds, raster, special text/bitmap hits and actual input remain open. The analytic trace suite does not certify full Player compatibility.

## 0.2517 — R06 · Prepared plane projection and bounds

Four new C89 [prepared plane](FVM_SCENE3D_PLANE_PREPARE.md) operations reuse the numeric projection layer: preparation, forward and inverse point mapping, and bounds of a wholly visible rectangle. No world or camera pointer is retained; four independent double rows retain separate W and Z/focal for eye proximity checks. A collapsed Z axis is allowed; a plane through the eye is rejected. All outputs are unchanged on failure. The original xyz point API and its computation order are unchanged.

[Native regression](../tests/avm2_scene3d_plane.cpp), [C89 tutorial](../examples/embedding/scene3d_plane/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_plane flashvm_tests_avm2_scene3d_math
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_(plane|math)$' -V
```

**Acceptance:** [GitHub Actions 51881472636](https://github.com/bhgv/flashVM/actions/runs/51881472636) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 3 early numeric/C ABI checks, 39 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 439 broad AVM2/SWF/worker/channel/mutex tests (423 passed, 16 skipped by profile, 0 failed), 7 C ABI and embedding tutorial checks. The new C tutorial produced bounds (160.000, 204.545, 200.000, 235.000), Stage point (176.923, 217.308) and local (40.000, 20.000). 70 ASC compilations, 71 interpreter/JIT pairs with nonzero native entries in every JIT run. Original Copy2D/Copy3D 13 lines and full perspective_projection 1444 lines, both ASC settings and engines, finite tolerance 1e-6. Links and line anchors checked in 16 reference/tutorial pages. Hardware rendering and other profiles are not certified.

These are numeric rectangle bounds, not arbitrary object or subtree bounds. Polygon clipping, rasterization, masks, actual shape hits and input are not implemented in this series.

## 0.2516 — R06 · Projected display coordinate queries

The [projection-state C ABI](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) samples world transform and nearest camera in the same live traversal, retaining scrollRect offsets. A no-callback pose probe preserves the exact original double affine path for an entirely flat chain. [DisplayObject.localToGlobal/globalToLocal](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) use the shared numeric projection and inverse in SWF 10; the new local3DToGlobal/globalToLocal3D methods are version gated at direct, dynamic and bound method dispatch. No pose promotion or camera mutation during the query. A failed numeric point projection or inverse uses NaN x/y.

[Native regression](../tests/avm2_scene3d_points.cpp), [AS3 fixture](../tests/fixtures/avm2/swf10/SpatialPointMovie.as), [SWF9 gate](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md), [C89 tutorial](../examples/embedding/scene3d_points/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_points flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_points$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialPointMovie.as \
  flashVM/examples/actionscript/swf10_spatial_points/SpatialPointTutorial.as
```

**Acceptance:** [GitHub Actions 51880479794](https://github.com/bhgv/flashVM/actions/runs/51880479794) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 38 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 438 broad AVM2/SWF/worker/channel/mutex tests (422 passed, 16 skipped by profile, 0 failed), 6 C ABI and embedding tutorial checks. 70 independent ASC compilations (optimized/unoptimized), 71 interpreter/JIT pairs with nonzero native entries in every JIT run. Original Copy2D and Copy3D: 13 trace lines; full `perspective_projection`: 1444 lines, both ASC settings and both engines, finite numerical tolerance 1e-6. Relative links and line anchors checked in 38 changed reference/tutorial pages. Hardware rendering and other build profiles are not certified by this run.

Projection is verified against analytic values and round trips, not the original Flash numerical trace for arbitrary 3D queries. Detached camera defaults and invalid intersections remain provisional. Raster, projected bounds, hit testing, masks and mouse/drag input integration remain open.

## 0.2515 — R06 · Atomic whole spatial Transform copy

[DisplayObject.transform](AVM2_DISPLAYOBJECT_TRANSFORM.md) from SWF 10 uses the new [copy C ABI](FVM_SCENE3D_CLIP_COPY_TRANSFORM.md) shared by interpreter and JIT. Retain the old SWF 9/AVM1 route. Matrix (including signed scale and authored angle state), affine and local color are copied into an independent destination; a 2D source clears the previous spatial pose. Destination children, parent and local camera are unchanged. Self-assignment retains the live Matrix3D. The shared transaction restores both maps on allocation failure and detaches the old reverse edge only after the final pose publication succeeds. Source getters may run script before the transaction; explicit side effects are retained.

[Native regression](../tests/avm2_scene3d_copy.cpp) tests both allocation sweeps, GC, independence, context isolation and getter exceptions. [AS3 SWF 10](../tests/fixtures/avm2/swf10/SpatialTransformCopyMovie.as), [shared SWF 9/10 2D movie](../tests/fixtures/avm2/swf9_spatial_gate/FlatTransformCopyMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_copy/README.md), [C89 tutorial](../examples/embedding/scene3d_copy/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_copy flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_copy$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTransformCopyMovie.as \
  flashVM/examples/actionscript/swf10_spatial_copy/SpatialCopyTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_transform_copy_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
```

**Acceptance:** [GitHub Actions 51878674863](https://github.com/bhgv/flashVM/actions/runs/51878674863) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 37 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 437 broad AVM2/SWF/worker/channel/mutex tests (421 passed, 16 skipped by profile, 0 failed), 5 C ABI and embedding tutorial checks. 66 independent ASC compilations (including optimized/unoptimized), 67 interpreter/JIT pairs with nonzero native entries in every JIT run. Original `geom_transform` Copy2D and Copy3D: 13 trace lines; full `perspective_projection`: 1444 lines, both ASC settings and both engines, finite numerical tolerance 1e-6. Relative links and line anchors checked in 24 changed reference/tutorial pages. Hardware rendering and other build profiles are not certified by this run.

Independent Copy2D/Copy3D reference confirms numeric matrix copying, **not all of geom_transform**. Preserving destination camera is the current chosen policy pending additional Flash evidence. Point projection, inverse conversion, projected rendering, bounds, masks, hit testing and Stage3D remain open.

## 0.2514 — R06 · Attached perspective camera

[Transform.perspectiveProjection](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) uses five new C89 functions in both engines. Assignment copies numeric settings; distinct read proxies share one target. Stage and context document root have separate implicit cameras; ordinary clips without a local assignment return null. An old proxy does not recreate a cleared camera; a new assignment is visible through it. Assignment does not promote the affine matrix. C outputs are caller-owned; atomic publication and GC are exercised with allocation failures. Fix native Stage recognition in the shared Transform adapter. Complex angle/focal arithmetic and nearest-camera search live in the C API, not duplicated in JIT.

[Native regression](../tests/avm2_scene3d_projection.cpp), [source movie](../tests/fixtures/avm2/swf10/AttachedProjectionMovie.as), [AS3 tutorial](../examples/actionscript/swf10_attached_projection/README.md), [C89 tutorial](../examples/embedding/scene3d_projection/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_projection flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_projection$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/AttachedProjectionMovie.as \
  flashVM/examples/actionscript/swf10_attached_projection/ProjectionTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_perspective_projection_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
```

Acceptance: [GitHub Actions 51876279928](https://github.com/bhgv/flashVM/actions/runs/51876279928) on Linux x86-64 and ARM64, **per architecture**: 36 focused native tests; broad 420 passed, 16 skipped, 0 failed out of 436 (skips are the previously documented profile exclusions); 56 labeled ASC compilations and 57 interpreter/native-JIT pairs (including a native timeline smoke); actual native entries with zero unexpected interpreter fallback. The unchanged Ruffle `perspective_projection` test source and its entire 1444-line expected stream at revision `02ba23c03a2c777d05ccc74af0cd5d733a23aebd` matched both ASC settings and both engines, on both architectures. This opt-in comparator preserves line count, nonnumeric text and punctuation exactly; finite numbers use relative/absolute tolerance 1e-6. All four C89 ABI/tutorial checks passed, and 33 changed reference/tutorial pages passed relative path and line-anchor checks. Supplementary legacy Transform checks: [GitHub Actions 51876792170](https://github.com/bhgv/flashVM/actions/runs/51876792170) — six per architecture (matrix/color, allocation rollback and legacy C ABI).

Exact Flash resize/noScale and nonfinite edge cases remain open; finite validation is also applied to standalone cameras. This is not a full Flash compatibility claim. Whole-Transform copy, projected coordinate conversion, rasterization, bounds, masks, hit testing and Stage3D remain open.

## 0.2513 — R06 · Bidirectional spatial scale and rotation

[DisplayObject spatial scalars](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md)
use the C89 [scale read](FVM_SCENE3D_CLIP_GET_SCALE.md),
[scale write](FVM_SCENE3D_CLIP_SET_SCALE.md),
[rotation read](FVM_SCENE3D_CLIP_GET_ROTATION.md) and
[rotation write](FVM_SCENE3D_CLIP_SET_ROTATION.md) ABI in both engines.
SWF 10 gains fixed nonenumerable scaleZ/rotationX/Y/Z; SWF 9 callers
do not see them. RotationZ aliases rotation in the old 2D route;
scaleZ and rotationX/Y promote the local affine on write. The live
matrix resource retains scalar-authoring state, signed scales, shear
and collapsed column directions. Rotation uses Rz*Ry*Rx in degrees.
Raw linear changes invalidate that state; translation-only changes do not.
No change to the numeric Matrix3D.decompose contract. Finite-only
coefficient validation, atomic affine/pose publication and GC are shared.

The [native regression](../tests/avm2_scene3d_translation.cpp) now tests
scale/angle defaults, promotion, negative and zero scales, angle normalization,
gimbal state, shear, homogeneous row, allocation rollback and GC.
The [new SWF trace](../tests/fixtures/avm2/swf10/SpatialBasisMovie.as),
[AS3 tutorial](../examples/actionscript/swf10_spatial_basis/README.md)
and [C89 tutorial](../examples/embedding/scene3d_clip/README.md) demonstrate
the same contract. Reproduce in the player-images profile:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_translation flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_translation$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialBasisMovie.as \
  flashVM/examples/actionscript/swf10_spatial_basis/SpatialBasisTutorial.as
```

Acceptance: [GitHub Actions 51873680510](https://github.com/bhgv/flashVM/actions/runs/51873680510)
on Linux x86-64 and ARM64, profile player-images. On each architecture:
35 focused tests passed (included in the broad suite); 419 passed, 16
skipped, zero failures out of 435 regressions. Fifty ASC-labelled compilations
and 51 interpreter/JIT run pairs (including both wrappers of the independent
displayobject_z numeric oracle). The spatial basis SWF had 18 native entries
and the tutorial three native entries, with both ASC optimization settings
on both architectures. Three C89 geometry/API/tutorial checks passed, including
signed-scale recovery after rotation. Relative source paths and line anchors
in 38 changed reference/tutorial pages passed. Native Windows and Android
executions were not exercised in this series.

Remaining: exact external Flash behavior for arbitrary signed scales, promotion
with defaults, shear, singular matrices and orientations near gimbal lock is
not established. Whole-Transform assignment, attached camera, perspective
rasterization, bounds, masks, input and Stage/Loader semantics remain open.
The original displayobject_z image setup is still not accepted.
R06 is open; this is numeric scalar support, not full Player 10/13 support.

## 0.2512 — R06 · Bidirectional DisplayObject translation

[DisplayObject.x/y/z](AVM2_DISPLAYOBJECT_Z.md) uses shared C89
[read](FVM_SCENE3D_CLIP_GET_TRANSLATION.md) and
[write](FVM_SCENE3D_CLIP_SET_TRANSLATION.md) operations. Reading absent Z
returns zero without promotion; writing Z, even zero, embeds the existing
affine pose. Spatial scalar writes preserve every other coefficient and
the live attachment identity. An affine-only X/Y keeps its original path.
The interpreter and JIT converge on the same publication barrier. Coercion
runs before selecting the current attachment; failed spatial writes preserve
the previous pose. SWF 9 excludes the new fixed z trait. Stage rejects a z write.

The [native regression](../tests/avm2_scene3d_translation.cpp) exercises
promotion, atomic allocation failures, GC, matrix identity and shared coordinate
readback. The [SWF fixture](../tests/fixtures/avm2/swf10/SpatialTranslationMovie.as),
[AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md) and
[C89 tutorial](../examples/embedding/scene3d_clip/README.md) demonstrate the
scalar and matrix paths. The SWF 9 gate checks dynamic visibility and reflection. Caller version is
also propagated through with-scope lookup; legacy button tests explicitly
select the SWF 9 profile.

The numeric method of external displayobject_z from pinned Ruffle revision
02ba23c03a2c777d05ccc74af0cd5d733a23aebd is checked by a
[separate runner](../tests/fixtures/avm2/swf10/run_displayobject_z_trace.py)
without its image and Stage.scaleMode setup. The original full movie returned
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) (-5) in both engines. The runner keeps the original numeric method
and the complete reference text; both document wrappers (Sprite and MovieClip)
passed the numeric comparison. The complete movie is not accepted; the Stage.scaleMode setup path requires
separate diagnosis.

Reproduce from repository root with the player-images profile used by the
[AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md):

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_translation flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_translation$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTranslationMovie.as
git -C ruffle-asc sparse-checkout add tests/tests/swfs/avm2/displayobject_z
python3 flashVM/tests/fixtures/avm2/swf10/run_displayobject_z_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_displayobject_z_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline --movieclip-wrapper
```

Acceptance: [GitHub Actions 51871686449](https://github.com/bhgv/flashVM/actions/runs/51871686449)
on Linux x86-64 and ARM64, profile player-images. On each: 35 selected tests
passed (included in the broad suite); 419 passed, 16 skipped, zero failures
out of 435 broad regressions. Forty-six independent ASC compilations (SWF 9
and 10, both optimization settings) produced 92 interpreter/JIT executions
per architecture: JIT runs used native entries with no interpreter fallback.
The translation movie had nine native entries in both ASC settings on both
architectures. Three C89 geometry/API/tutorial checks passed. Relative source
paths and line anchors in 30 changed reference/tutorial pages passed.
The native Windows and Android builds were not exercised in this series.

Remaining: Scale/rotation synchronization, camera attachment, whole-Transform
assignment, projected rasterization, bounds, masks, input and Stage/Loader
semantics. The finite-only spatial policy is intentionally explicit; unusual
nonfinite inputs and the external image comparisons are not established Flash
Player compatibility. R06 remains open.

## 0.2511 — R06 · Live Matrix3D attachments through a common C ABI

[Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) now returns the exact bound
object. A second owner is rejected (#2189); a detached object may be attached
again. Raw data and position reads, clone() and relative matrices remain copies.
The same [binding](FVM_SCENE3D_CLIP_BIND_MATRIX3D.md),
[lookup](FVM_SCENE3D_CLIP_GET_MATRIX3D.md) and
[mutation](FVM_SCENE3D_MATRIX3D_SET.md) C89 functions serve both AVM2 engines
and native hosts. Typed, dynamic and bound invokes share the mutation barrier.
Numeric set_pose and set_transform retain their independent-copy contracts.
Failed allocations preserve both managed edges, affine and matrix coefficients.
The full and background collectors trace both edges and retire unreachable cycles.

The [native regression](../tests/avm2_scene3d_attachment.cpp) sweeps allocation
boundaries, foreign contexts, numeric binding/clearing, redraw and both GC
paths with both string policies. The [SWF fixture](../tests/fixtures/avm2/swf10/MatrixAttachmentMovie.as),
[AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md) and
[C89 tutorial](../examples/embedding/scene3d_clip/README.md) demonstrate
live identity, mutation, cloning and detachment. Reproduction follows the 0.2509
ASC commands and the new reference pages.

[GitHub Actions 51863740599](https://github.com/bhgv/flashVM/actions/runs/51863740599)
confirmed the initial implementation on Linux x86-64 and ARM64: 418 of 434
passed, 16 skipped, zero failures, 34 focused C++ tests, three C89 checks and
80 ASC/SWF playbacks per architecture, including the pinned unmodified
[TransformBasics](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics)
source and recorded output. Both ASC optimization settings and both engines
matched that reference. A local executor was unavailable.

[Final acceptance 51865631206](https://github.com/bhgv/flashVM/actions/runs/51865631206)
repeated all counts on both architectures with the expanded compose/reentrant
callback fixture, new C89 live mutation tutorial and RU/EN documentation.
The C example printed live 80.000 20.000; both engine/optimization pairs
matched the complete SWF oracle. Relative paths and line anchors in 67
changed reference/tutorial pages passed. The source index generator identified
10 scoped pages for refresh; unrelated pages are kept unchanged.

Still open: reverse scalar-to-Matrix3D synchronization, attached camera,
Transform copying, projected rendering/viewport/hit tests and the full
geom_transform corpus. This completes the attachment slice, not R06 or the
SWF 10 profile.


## 0.2510 — R06 · Transform null transitions and Matrix3D text

In SWF 10, [Transform.matrix](AVM2_TRANSFORM_MATRIX.md) promotes the local
affine to Matrix3D when written with null; an already spatial pose is
unchanged. [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) written with
null resets the local affine to identity. Both operations reuse the C89
conversion and transactional setter. Passing two nulls to the separate
numeric API still preserves affine. SWF 9 behavior remains unchanged.

Default Matrix3D string conversion returns [object Matrix3D];
getRelativeMatrix3D(null) uses the precise TypeError #2007 text from the
[TransformBasics oracle](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics).
Transitions follow the
[recorded geom_transform trace](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/geom_transform/output.txt).
This is a partial correction, not acceptance of the external corpus: live
Matrix3D ownership, scalar synchronization, camera, Transform copying and
rendering remain open.

The [SWF 10 fixture](../tests/fixtures/avm2/swf10/SpatialTransformMovie.as),
[SWF 9 fixture](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as) and
[AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md)
exercise new transitions, text and the historical SWF 9 error.
Sources were prepared through GitHub after the local executor disconnected.
Reproduction: compile with ASC and run both engines using the 0.2509 commands.

[GitHub Actions 51861147601](https://github.com/bhgv/flashVM/actions/runs/51861147601)
confirmed 417 of 433 regressions passed, 16 skipped, zero failures on each
of Linux x86-64 and ARM64, plus the 33 C++ programs, three C89 checks and 72
ASC/SWF playbacks. All verified JIT runs entered native code. Relative links
and line anchors in 12 reference and tutorial pages were checked, and the
source-link generator did not require changes in those pages. Unrelated
historical pages were not reformatted. Local builds were unavailable for this
series because the executor disconnected; the evidence is from CI.


## 0.2509 — R06 · AS3 Transform spatial snapshots and atomic 2D/spatial transitions

SWF 10 [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) and
[Transform.getRelativeMatrix3D](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.md) now use the
common native clip storage and C89 API from both engines. The adapter checks the
calling ABC's container version, exposes the same typed, runtime-name and bound
method behavior, advertises nonenumerable fixed members and rejects the new
members for a SWF 9 caller.

[fvm_scene3d_clip_set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.md) copies all
16 binary32 entries and synchronizes the unprojected XY affine fallback in one
operation. Invalid input or an allocation failure preserves both matrices.
Affine assignment clears the spatial snapshot, and a null spatial assignment
clears it while keeping the current XY fallback. The numeric-only set_pose
retains its independent storage behavior. AS3 matrix returns null for an
explicit pose; matrix3D returns a fresh managed snapshot or null.

[fvm_scene3d_clip_relative_pose](FVM_SCENE3D_CLIP_RELATIVE_POSE.md) computes
inverse(target_world) * source_world for real native clips, including viewport
content origins. The C outputs are transactional. The AS3 binding returns
null when no source ancestor has an explicit pose. Both new C calls use the
existing native storage and checked math without duplicated JIT arithmetic.

[Native regression](../tests/avm2_scene3d_clip.cpp) checks mixed ancestry,
relative coordinates, singular and foreign targets, allocation failure at every
boundary for initial spatial assignment, replacement and return to 2D; clear
preserves the current affine. [SWF 10 fixture](../tests/fixtures/avm2/swf10/SpatialTransformMovie.as)
checks typed/late reads, writes, bound method, reflection and exceptions.
[SWF 9 fixture](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as)
checks member absence, reflection and reference errors. Both are compiled by
ASC without and with optimization and played in the interpreter and native
JIT. The [AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md)
and [C89 tutorial](../examples/embedding/scene3d_clip/README.md) include expected
traces, ownership and per-member API links in both languages.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_clip flashvm_tests_avm2_timeline flashvm_examples_embedding_scene3d_clip_main
ctest --test-dir build-r06 -R '^(flashvm_tests_avm2_scene3d_clip|flashvm_examples_embedding_scene3d_clip_main)$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r06/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTransformMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r06/flashvm_tests_avm2_timeline --swf-version 9 flashVM/tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as
```

The pinned ASC checkout steps are in the tutorial. The unprojected XY fallback
is not perspective rendering. Coherent scalar mutation, whole Transform copy,
attached cameras, exact Player null and relative scrollRect/Stage semantics,
projected pixels/bounds/masks/input, mixed Loader versions and serialization
remain open. R06 is not complete.

Local x86-64: 33 C++ regression programs, 56 compiler-generated SWF 10
playbacks (including the pinned Vector fixtures), four SWF 9 playbacks and
12 playbacks of the three AS3 tutorials in both engines and optimization
settings. Total 72 ASC/SWF playbacks. The new SWF 10 fixture, SWF 9 fixture and
spatial-tree tutorial have respectively 7, 6 and 3 native entries per JIT
run, with no interpreter fallback. Strict C90/C++98 compilation passed; the
C89 tutorial printed relative 5.000 7.000 0.000, fallback 50.000 20.000,
reset 10.000 20.000. Both new C ABI symbols were verified with nm.

The new native operations and C++ regression also passed ASan/UBSan when
linked to the remaining uninstrumented headless library (leak detection off).

**Open compatibility check.** The independent
[Shumway/Ruffle TransformBasics oracle](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics) was compiled with ASC
optimization on and off and played in both engines. All four reference trace
comparisons differed. The staged snapshots currently accept assignment of one
Matrix3D to two clips; Player rejects the second attachment with ArgumentError
#2189. Matrix3D string conversion is [object Object] instead of [object Matrix3D];
the null-target TypeError message differs (code #2007 is covered by our test).
After the accepted second assignment, the second object has a pose instead of
the oracle's null after rejection. This oracle is not acceptance evidence;
a single-owner managed Matrix3D attachment, mutation synchronization and
accurate string representation remain necessary. These four comparisons were
additional to the 72 successful playbacks.

[GitHub Actions 51858675041](https://github.com/bhgv/flashVM/actions/runs/51858675041)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **417 passed, 16 skipped and zero failed
out of 433** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.
Additionally all 72 positive ASC/SWF trace playbacks and three checks of
the C89 API and tutorials passed on each architecture. The four external
TransformBasics comparisons described above remain separate, failing local checks.

## 0.2508 — R06 · Native clip pose snapshots and spatial ancestry

Three new [C89 operations](SCENE3D_CLIP.md) connect the spatial numeric layer
to real native MovieClip nodes: [`fvm_scene3d_clip_set_pose`](../include/flashvm/scene3d.h#L126),
[`fvm_scene3d_clip_get_pose`](../include/flashvm/scene3d.h#L134), and [`fvm_scene3d_clip_world_pose`](../include/flashvm/scene3d.h#L148).
The [shared implementation](../src/capi/scene3d_clip.cpp) stores an independent
managed Matrix3D snapshot in the traced private clip state. Publication is
transactional; clearing the edge returns future numeric queries to the
current affine pose. No user-data pointer or mutable script matrix is retained.

World composition follows physical parent edges, embeds ordinary affine nodes,
applies scrollRect's content offset before spatial projection, reports whether
any explicit pose was found, and rejects invalid, cyclic or overlong graphs.
The binary32 matrix and flag are written together only on success. Legacy
affine rendering is deliberately unchanged. Normal affine reads retain their
existing conversion/callback semantics.

The new [live graph regression](../tests/avm2_scene3d_clip.cpp) exercises
real native parent and child creation, snapshot ownership, mixed hierarchy,
viewport offsets in Z, inverse picking, traced string GC, allocator-failure
rollback for initial insertion and replacement, foreign contexts, malformed
and cyclic ancestry, clearing and detach. Strict C++98 checks with warnings
as errors passed. The [C89 tutorial](../examples/embedding/scene3d_clip/README.md)
and [Russian tutorial](../examples/embedding/scene3d_clip/README.ru.md) print
pose 1 stage 70.000 43.500 followed by pose 0 stage 40.000 37.000. All
three public functions have separate Russian/English reference pages, connected
to the source, tutorial, API index and example catalog.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_clip flashvm_tests_scene3d_api flashvm_examples_embedding_scene3d_clip_main flashvm_examples_embedding_scene3d_pick_main
ctest --test-dir build-r06 -R '^(flashvm_tests_(avm2_scene3d_clip|scene3d_api)|flashvm_examples_embedding_scene3d_(clip|pick)_main)$' -V
```

Local x86-64 headless: 33 C++ tests, the C90 numeric ABI test, both C89
tutorials and 60 compiler-generated SWF playbacks passed. All three new
symbols have unmangled C linkage. The new native geometry query has no
separate interpreter/JIT implementation; future AS3 dispatch should call
the same API. The existing AVM2 native JIT cases were rerun, not replaced by
a numeric-only test.

Still open: coherent DisplayObject scalar transforms and Transform.matrix3D,
attached perspective, AS3 version gates, projected pixels, bounds and input
hit testing. Spatial poses currently affect only the new numeric query,
not rendering or the old Transform.matrix. Pose transport and Stage coverage
remain unaccepted. R06 is not complete.

[GitHub Actions 51856154725](https://github.com/bhgv/flashVM/actions/runs/51856154725)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **417 passed, 16 skipped, zero failed out of 433**
in the selected regressions. The existing AVM2 fixtures confirmed native JIT.
The separate C ABI test and both C89 tutorials also passed on both architectures.

The documentation-only revision adds a [geometry method reference](AVM2_SWF10_GEOMETRY_REFERENCE.md)
with 41 constructor/method contracts, each in English and Russian (82 pages).
It includes signature, parameters, result, mutation, errors, ownership,
threading, limits, source references and an executable fragment with expected trace.
The tutorial README now links the demonstrated APIs individually. All 41
fragments were assembled into a document class and compiled by ASC with
optimization on and off. Four local x86-64 playbacks (both engines and both
optimization settings) matched all traces; each JIT run had 44 native entries
and zero fallback. Markdown was expanded after CI, with no runtime or test
source changes.

## 0.2507 — R06 · Shared spatial scene math and C89 interface

The numeric foundation of R06 is now implemented in
[scene3d_math.cpp](../src/avm2/scene3d_math.cpp), using the existing
Matrix3DData and Vector3DData layer.
It embeds affine transforms in spatial homogeneous matrices, composes
parent and child transforms, computes source relative to a target,
projects around a supplied camera center, and finds local x/y on a
tilted plane from a stage pixel. The inverse plane computation also
works for a collapsed local Z axis, but rejects an eye-plane
intersection or collapsed projected area. Invalid or nonfinite inputs
do not publish invalid positions.

The [C89 embedding interface](../include/flashvm/scene3d.h) exposes
[fvm_scene3d_from_affine](../include/flashvm/scene3d.h#L70), [fvm_scene3d_compose](../include/flashvm/scene3d.h#L77), [fvm_scene3d_relative](../include/flashvm/scene3d.h#L87),
[fvm_scene3d_project](../include/flashvm/scene3d.h#L99) and [fvm_scene3d_unproject](../include/flashvm/scene3d.h#L111). Its
[implementation](../src/capi/scene3d.cpp) uses the same math, with
transactional pointer and coefficient checks. All data belongs to
the caller; no VM context, allocation, callbacks or graphics device.
Matrices use binary32 coefficients and the camera uses double coordinates.
This adds a reusable C ABI for future scene integration, without
changing the existing 2D transform path.

See the [API guide](SCENE3D_MATH.md) /
[RU](SCENE3D_MATH.ru.md) and the [plane picking tutorial](../examples/embedding/scene3d_pick/README.md) /
[RU](../examples/embedding/scene3d_pick/README.ru.md), including line-by-line
bilingual comments, ownership, error handling and an expected output.
Geometry, projection and AMF3 headers also receive additional Russian
descriptions of members and retained state.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_math flashvm_tests_scene3d_api flashvm_examples_embedding_scene3d_pick_main
ctest --test-dir build-r06 -R '^(flashvm_tests_(avm2_scene3d_math|scene3d_api)|flashvm_examples_embedding_scene3d_pick_main)$' -V
```

[Numeric regression](../tests/avm2_scene3d_math.cpp) covers 357 tilted points,
mixed hierarchies, sibling-relative coordinates, homogeneous matrices,
singular and eye-plane cases. A [C test](../tests/scene3d_api.c)
exercises the exported C linkage, hierarchy, projection, inverse plane,
alias validity and transactional errors. Local isolated C90/C++98
strict builds, ASan/UBSan with leak detection disabled, and linkage against
the full x86-64 headless runtime passed. The runnable tutorial prints
stage 58.333 38.889 and local 25.000 10.000.

This is a numerical foundation, not complete R06 acceptance. Actual
DisplayObject z/scaleZ/rotationX/rotationY, Transform.matrix3D and
perspective attachment, projected display bounds, shared render and
input coordinates, masks, and device integration remain to be implemented
and tested; no Stage3D support is claimed.

The complete local selected run passed 32 C++ executables, the C ABI
regression, the C tutorial and 60 compiler-generated SWF playbacks.
The new C ABI symbols were verified with nm as unmangled exports.

[GitHub Actions 51854127471](https://github.com/bhgv/flashVM/actions/runs/51854127471)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **416 passed, 16 skipped and zero failed
out of 432** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed the existing AVM2 native JIT regressions.
The C89 spatial API and runnable tutorial also passed in both jobs
(two additional tests outside the 432-test set). Five individual API reference
pages are available in each language, linked from the guide and tutorial. Their
C89 syntax snippets and relative links were checked after the CI run.

## 0.2506 — R04 and R05 · Dictionary AMF3 and matrix orientation

[Dictionary AMF3](../src/avm2/amf3_dictionary.hpp) adds marker 0x11
to ByteArray object encoding 3 in SWF 10 and later. The
[reader](../src/avm2/amf3_read_dictionary.inc) and
[writer](../src/avm2/amf3_write_dictionary.inc) retain the weak-key flag,
string and serializable object keys, cyclic references and aliases.
The writer snapshots live pairs under roots and tracks object identity
independently of movable GC slot numbers. Integer keys serialize as
decimal strings; collisions between an integer and the same string
are refused with #2004 without changing the existing ByteArray,
position or source Dictionary. Other primitive wire keys, nested
unsupported classes, AMF0 Dictionary and unversioned SOL/transport
remain outside this implementation.

[Matrix3D components](../src/avm2/matrix3d_components.cpp) and their
[typed AVM2 bridge](../src/avm2/matrix3d_component_values.cpp) add
decompose and recompose with Orientation3D.EULER_ANGLES,
AXIS_ANGLE and QUATERNION. The three Vector3D snapshots are independent
of their source matrix. Signed fractional translations, nonuniform
scale, odd reflections on Z, gimbal lock, collapsed axes and recovery
are covered. Affine decomposition strips shear and perspective,
and uses a deterministic basis for zero scales. The numeric behavior
is documented for the implemented cases, including
[reference compose traces](https://github.com/ruffle-rs/ruffle/blob/358beabf5a49807bafd0122a73ff62514ceb4b9a/tests/tests/swfs/avm2/matrix3d_compose/output.txt)
and [edge cases](https://github.com/ruffle-rs/ruffle/blob/7d0d83720234d77654ed56eaabf0bcc7230bd1a5/tests/tests/swfs/avm2/matrix3d_recompose_edge_cases/output.txt).
Orientation3D participates in the existing SWF 10 admission gate.

[Matrix interpolation](../src/avm2/matrix3d_interpolate.cpp) adds
static interpolate and instance interpolateTo: linear translation,
normalized shortest-arc quaternion interpolation, alias-safe updates
and rejection of an invalid rotation. Raw scaled bases contribute to
rotation extraction, but scale and shear are not interpolated by this
implementation. The [later-version reference](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/matrix3d_interpolate/output.txt)
informed the numeric sample; it does not establish Player 10 parity
for all inputs.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_dictionary_amf flashvm_tests_avm2_matrix3d_components flashvm_tests_avm2_matrix3d_interpolate flashvm_tests_avm2_vector_nested flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(dictionary_amf|matrix3d_components|matrix3d_interpolate)' -V
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as flashVM/examples/actionscript/swf10_*/*.as
```

[AMF tests](../tests/avm2_dictionary_amf.cpp) cover distinct wire bytes,
keys, truncation, limits, weak/strong GC, version boundaries and faults.
[Component tests](../tests/avm2_matrix3d_components.cpp) compare 27 traces,
eight errors and numeric round trips. [Interpolation tests](../tests/avm2_matrix3d_interpolate.cpp)
compare five traces, six errors and rotations including short arcs.
These run in both engines with native entries where supported.
[ComponentsMovie](../tests/fixtures/avm2/swf10/ComponentsMovie.as),
[DictionaryMovie](../tests/fixtures/avm2/swf10/DictionaryMovie.as)
and [InterpolationMovie](../tests/fixtures/avm2/swf10/InterpolationMovie.as)
compile real SWF 10 ABC via ASC in both optimization settings.

Local x86-64 headless tests passed 31 executables and 60 ASC playbacks
(13 fixtures plus two tutorials, two optimization settings, two engines). Strict C++98
checks of the new component, interpolation and codec sources passed.
The isolated Dictionary changes also passed ASan/UBSan with leak
detection disabled.

### Nested typed containers

[Vector type binding](../src/avm2/vector_types.cpp) resolves two levels of
`Vector.<Vector.<T>>` for int, uint, Number, *, Object and flash.geom.Vector3D.
Two passes handle forward TypeName references. Static and runtime types share
class identity and qualified names. Rows default to null. The outer Vector
checks the exact inner specialization and retains references across collection.
An incompatible row raises #1034 without replacing the old value.
Static uses and dynamic applications of a third level return
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48). AMF3 writing of nested specializations fails before
publishing bytes because nested class aliases are not implemented.
A graph containing ordinary one-level vectors inside `Vector.<*>` still works.

[The SWF test](../tests/avm2_vector_nested.cpp) checks 17 traces and three
errors per engine, SWF 9 rejection, duplicate type identities, a cycle with
a shared row, enumeration and unsupported depth/serialization.
[The ASC movie](../tests/fixtures/avm2/swf10/NestedVectorMovie.as) exercises
all six base types and checks 12 trace lines with both optimization settings.
On Linux x86-64 both engines passed, including five native entries for each
compiled variant. ASan and UBSan passed for avm2_vector_nested, avm2_vector,
avm2_vector_amf and avm2_vector_collections with leak detection disabled.

### API guides and runnable tutorials

New bilingual guides cover [geometry](AVM2_SWF10_GEOMETRY.md) /
[RU](AVM2_SWF10_GEOMETRY.ru.md) and [typed containers / AMF3](AVM2_SWF10_CONTAINERS.md) /
[RU](AVM2_SWF10_CONTAINERS.ru.md). The runnable, line-commented
[spatial projection tutorial](../examples/actionscript/swf10_geometry/README.md) /
[RU](../examples/actionscript/swf10_geometry/README.ru.md) and
[shared typed graph tutorial](../examples/actionscript/swf10_typed_data/README.md) /
[RU](../examples/actionscript/swf10_typed_data/README.ru.md) include expected traces,
build instructions, API links, ownership, usage and restrictions.
The ASC harness executes both tutorials in both engines and optimization settings.

R04 and R05 remain partial. Arbitrary Vector specializations beyond two levels and
full generic semantics, unsupported Dictionary keys and AMF paths,
Matrix3D.pointAt and Utils3D.pointTowards, exhaustive nonfinite and
singular sign parity and the R06 display-tree integration remain open.

[GitHub Actions 51853363389](https://github.com/bhgv/flashVM/actions/runs/51853363389)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **415 passed, 16 skipped and zero failed
out of 431** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2505 — R05 · Matrix3D, perspective and homogeneous projection

[Matrix3D](../src/avm2/matrix3d.cpp) now has binary32 column-major
coefficients, independent rawData and position objects, determinant,
clone, identity, transpose and inversion. Singular inversion leaves
the matrix unchanged. Append and prepend support full matrix
composition, translation, scale and rotation with an optional pivot.
transformVector, deltaTransformVector and transformVectors use the
same numeric implementation from both execution engines. The
[math layer](../src/avm2/matrix3d_math.cpp) preserves fractional
coordinates and the homogeneous row for general 4x4 products.

The standalone [PerspectiveProjection](../src/avm2/perspective.cpp)
starts with a horizontal field of view of 55 degrees on a 500-pixel
surface, a copied Point center and mutually converted focal length
and angle. Invalid limits produce #2182 or #2186, null center produces
#2007. toMatrix3D returns a fresh matrix with depth in the homogeneous
coordinate. The center is reserved for applying the camera to the
display tree in R06.

[Utils3D](../src/avm2/utils3d.cpp) implements projectVector and
projectVectors for typed numeric buffers. It preserves the input UV
coordinates, writes the reciprocal homogeneous depth in T and
grows short nonfixed destinations. Nulls, type errors and fixed
short buffers are checked.

Reproduce with the SWF 10 profile and pinned ASC checkout of 0.2504.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_matrix3d flashvm_tests_avm2_utils3d flashvm_tests_avm2_projection flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(matrix3d|utils3d|projection)$' -V
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as
```

[Matrix tests](../tests/avm2_matrix3d.cpp) check 32 traces and eight
errors, including singular matrices and rotations around nonzero pivots.
[Projection tests](../tests/avm2_projection.cpp) compare four focal
lengths with the [independent reference output](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/perspective_projection/output.txt),
four traces and six errors. [Utils3D tests](../tests/avm2_utils3d.cpp)
check seven traces and five errors, including the recorded
[projection values](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/utils3d/output.txt).
All three check SWF 10 admission and native entries when JIT is available.
The original [Matrix3DMovie](../tests/fixtures/avm2/swf10/Matrix3DMovie.as),
[ProjectionMovie](../tests/fixtures/avm2/swf10/ProjectionMovie.as) and
[Utils3DMovie](../tests/fixtures/avm2/swf10/Utils3DMovie.as) also
exercise real ASC-generated ABC in both modes.

R05 remains partial: decomposition, recomposition, orientation,
interpolation and aiming are still open in this version. R06 scene
integration and inverse hit testing, GPU rendering, remaining APIs
and exhaustive nonfinite behavior have not been accepted.

Local Linux x86-64 headless verification passed 26 executables and
36 ASC playbacks (nine cases, two optimization settings, two engines).
The new sources passed strict C++98 syntax checks with warnings as errors.

[GitHub Actions 51852015373](https://github.com/bhgv/flashVM/actions/runs/51852015373)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **411 passed, 16 skipped and zero failed
out of 427** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2504 — R04 and R05 · ASC, weak Dictionary values and Vector3D

The independent [ASC tests](../tests/fixtures/avm2/swf10/run_asc_trace.py)
exposed a runtime lookup failure (#1065) when the compiler emits a
Multiname containing the public, AS3 and __AS3__.vec namespaces.
[Factory lookup](../src/avm2/builtin_names.cpp) now recognizes the package
in a set before applytype. Static TypeName binding still checks a qualified
base. Deleting a numeric Vector property reports success while keeping the
dense element. Reference searches accept an Object probe.

A weak [Dictionary](../src/avm2/library_dictionary.cpp) previously kept
its value alive even after the key expired. After final marking, the
[owner sweep](../src/gc/common/weak_object.cpp) drops the private pair's
value edge. An otherwise unreachable value can be reclaimed on the next
collection. A strong path from the value back to the key still keeps it
alive. [The test](../tests/avm2_dictionary_gc.cpp) covers both engines,
both collectors, both string policies, finalizer revival, reuse and teardown.
The isolated GC change reproduced the old failure and passed ASan/UBSan
on Linux x86-64 with leak detection disabled.

[Vector3D](../src/avm2/vector3d.cpp) exposes x/y/z/w, length, lengthSquared,
three shared axes, clone, toString and spatial operations including dot and
cross products, normalization, projection, angle and distance. Its
[math](../src/avm2/vector3d_math.cpp) preserves fractional coordinates.
The asymmetric fourth-coordinate nearEquals test follows
[recorded Player output](https://github.com/ruffle-rs/ruffle/blob/4e689c6c17dbf62273f611a5fa8bb7d3c00650a3/tests/tests/swfs/avm2/vector3d/output.txt#L212-L224).
The [SWF fixture](../tests/avm2_vector3d.cpp) compares 43 traces and
seven errors per engine, checks GC and rejects SWF 9. `Vector.<Vector3D>`
adds nullable typed elements, exact class identity and checked assignments.
AMF3 for that additional specialization, other classes, full namespace
precedence and later Player APIs remain open. R04 and R05 are partial.

Reproduce with the player-images profile below, Java and Python 3.
Only compile-time imports use the pinned Ruffle sources. The VM loads
the generated test SWFs, never the import library. Original documents
[VectorMovie](../tests/fixtures/avm2/swf10/VectorMovie.as) and
[Vector3DMovie](../tests/fixtures/avm2/swf10/Vector3DMovie.as) run alongside
four external reference cases. No external binaries are vendored.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector3d flashvm_tests_avm2_dictionary_gc flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(vector3d|dictionary_gc)$' -V
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals tests/tests/swfs/avm2/{vector_enumeration,vector_int_access,vector_int_delete,array_vector_null_callback}
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as
```

Local Linux x86-64 headless verification passed 23 executables and
24 ASC playbacks (six cases, two optimization settings, interpreter
and native JIT). This checks compiler-generated ABC against expected
traces, without claiming an Adobe playerglobal or hardware GPU check.

[GitHub Actions 51850940541](https://github.com/bhgv/flashVM/actions/runs/51850940541)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **408 passed, 16 skipped and zero failed
out of 424** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2503 — R04 · Vector callbacks, splice and sort

[Callbacks](../src/avm2/vector_callbacks.cpp) implement map, filter, some,
every and forEach. They snapshot the initial length, read each element
live and root the current item, index, receiver, callback result and
unpublished output. Predicate methods use strict Boolean results.
A direct SWF 10 AS3::map call executes the callback and yields undefined.
The public map returns a new Vector with the input specialization.

[Splice](../src/avm2/vector_splice.cpp) returns a variable-length Vector
of the removed items. It supports negative offsets and delete counts.
The historical SWF 10 behavior allows splice to resize a fixed Vector,
preserving its fixed flag. Coercion can run user code after the tail moves,
so the destination is checked again for each insertion.
[Sort](../src/avm2/core_calls.inc) reuses the [Array ordering code](../src/avm2/array_sort.cpp)
for numeric, text, descending, unique, index and comparator modes. Direct
AS3::sort returns the receiver. Both engines use the existing shared
AVM2 handlers. The SWF admission ceiling is unchanged.

Behavior references include [VectorImpl.as](https://github.com/adobe/avmplus/blob/master/core/VectorImpl.as),
[VectorClass-impl.h](https://github.com/adobe/avmplus/blob/master/core/VectorClass-impl.h)
and [AVMPlus version switches](https://github.com/adobe/avmplus/blob/master/core/AvmCore.cpp#L5950-L5973).
The [callback](../tests/avm2_vector_callbacks.cpp), [splice](../tests/avm2_vector_splice.cpp)
and [sorting](../tests/avm2_vector_sort.cpp) tests use original SWF 10 bytecode.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector_callbacks flashvm_tests_avm2_vector_splice flashvm_tests_avm2_vector_sort
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector_(callbacks|splice|sort)$' -V
```

Local Linux x86-64 runs passed in the interpreter and native JIT,
including 13 callback movies, 16 splice traces, four splice faults,
GC, mutation during conversion, throw propagation and work limits.
Separate coverage is still needed for extracted AS3 namespace closures,
mixed namespace sets, independent compiler output, exact sort tie order
and further Vector element types. R04 remains open.

[GitHub Actions 51850135057](https://github.com/bhgv/flashVM/actions/runs/51850135057)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **406 passed, 16 skipped and zero failed
out of 422** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2502 — R04 · Vector conversions, methods, enumeration and AMF3

[Class conversion](../src/avm2/vector_conversion.cpp) preserves identity
and fixed length for the same specialization. For a different Vector,
Array or indexed object it reads length once, then fetches and coerces
each element into a rooted, variable-length result. The four call forms
share the [AVM2 C ABI](../src/avm2/handlers.cpp) in both execution modes.
[Live enumeration](../src/avm2/enumeration.cpp) uses one-based cursors,
numeric zero-based keys and current values. Shrinking terminates stale cursors.

[Front edits](../src/avm2/vector_value.cpp) add shift and unshift.
[Sequence methods](../src/avm2/vector_methods.cpp) add reverse, slice,
concat, indexOf, lastIndexOf, join, toString and toLocaleString.
SWF 10 concat appends argument blocks in reverse order. The
[AVMPlus implementation](https://github.com/adobe/avmplus/blob/master/core/VectorImpl.as)
documents these legacy semantics. Join bounds recursion and preserves NUL bytes.

ByteArray AMF3 [reading](../src/avm2/amf3_read_vector.inc) and
[writing](../src/avm2/amf3_write_vector.inc) cover markers 0x0d–0x10,
big-endian numbers, fixed length, object and string references and cycles.
The object marker distinguishes wildcard (*) from unnamed Object.
A known SWF 10 or later script is required. Other class aliases, AMF0,
unversioned SOL and transports remain outside this support.

Use the player-images profile below and run the [collection](../tests/avm2_vector_collections.cpp),
[method](../tests/avm2_vector_methods.cpp) and [wire](../tests/avm2_vector_amf.cpp) fixtures.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector flashvm_tests_avm2_vector_collections flashvm_tests_avm2_vector_methods flashvm_tests_avm2_vector_amf
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector(_collections|_methods|_amf)?$' -V
```

Local Linux x86-64 headless tests passed in the interpreter and native
JIT without fallback. Collection and method fixtures compare 19 and 28
traces, five and three errors per mode, and a work limit. The AMF3 fixture
checks independent bytes, GC, truncation, bounds and the SWF 9 rejection.
R04 remains open for callback methods, splice, sort, other element classes,
nested specializations, compiler coverage and independent SWFs.

[GitHub Actions 51849342842](https://github.com/bhgv/flashVM/actions/runs/51849342842)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **403 passed, 16 skipped and zero failed
out of 419** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2501 — R04: five Vector specializations and applytype

[Vector type binding](../src/avm2/vector_types.cpp) resolves the built-in
`__AS3__.vec::Vector` factory and statically named `Vector.<int>`,
`Vector.<uint>`, `Vector.<Number>`, `Vector.<*>` and `Vector.<Object>`.
ABC applytype (0x53) uses the same [C ABI call handler](../src/avm2/handlers.cpp)
from the interpreter and native JIT. Each specialization has its own class
token and exact reference type; `Vector.<*>` and `Vector.<Object>` are distinct.
Unimplemented element class parameters are not silently equated to Object.
The linker and builtin class materialization gate the new feature to SWF 10.

[Dense storage](../src/avm2/vector_value.cpp) supports construction with
length/fixed, canonical unsigned index reads and writes (including an append
at length), length/fixed accessors, push and pop. Numeric elements initialize
to zero; reference elements initialize to null. Assignment uses the existing
AS3 coercion, and push stages rooted converted values before resizing.
The shared [GC edge visitor](../src/gc/common/edges.cpp) traces managed
elements and strings. Capacity growth and copying charge the existing
configured memory limit and execution work scope. The native implementation
is original; [AVMPlus Vector semantics](https://github.com/adobe/avmplus/blob/master/core/VectorClass-impl.h)
were consulted for default values, fixed length and empty pop behavior.

[The executable fixture](../tests/avm2_vector.cpp) exercises five type
identities, 20 trace values, typed global slots, seven runtime error paths,
version/stack admission and collection with live object/string elements.
Build and run using the player-images profile below:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector$' -V
```

Validation: local C++98 syntax checks, including -Wall/-Wextra on the new
units, passed. A standalone ASan/UBSan check of fixture ABC structure and
static type mapping also passed (leak detection unavailable locally).
[Native CI run 51847526053](https://github.com/bhgv/flashVM/actions/runs/51847526053)
passed the three specialized Vector, TypeName and domain-memory tests
and the selected SWF/AVM2/codecs/worker/channel/mutex regressions on
Linux x86-64 and ARM64: **400 passed, 16 skipped, zero failed out of 416**
per architecture. The specialized fixture confirmed native JIT and zero
fallbacks. The verification branch contains identical runtime/test files.
This is a subset: class application to other authored/native reference types,
nested runtime specializations, casting from other containers, other Vector
methods, enumeration, AMF3 Vector serialization and compiler lowering remain
open. R04 is not complete.

## 0.2500 — R04: bounded ABC TypeName parsing

The ABC 46.16 reader now retains the base and single argument of a TypeName
instead of skipping its operands. It checks arity, nonzero base and both pool
indices, and accepts argument zero for the wildcard type. [Name graph validation](../src/avm2/generic_names.cpp)
accepts forward references, rejects a parameterized base and detects cycles
in the argument graph in linear time without recursion. The transient mark
array is bounded by the ABC allocation allowance. The movie linker admits
these records from SWF 10; SWF 9 returns UNSUPPORTED. TypeName parsing is a
prerequisite, not a claim that runtime Vector types are available. Runtime
class binding, applytype, typed Vector operations and AMF3 remain open.

[The fixture](../tests/avm2_generic_names.cpp) checks five retained links,
eight malformed records, 6000-node forward and cyclic chains, budget handling,
SWF 9/10 admission, and actual execution of an initializer with an unused
TypeName pool in both interpreter and native JIT. Reproduce in the profile
below with `cmake --build build-r04 --target flashvm_tests_avm2_generic_names`
and `ctest --test-dir build-r04 -R '^flashvm_tests_avm2_generic_names$' -V`.

Validation: local C++98 syntax checks and an additional ASan/UBSan
100,000-node graph check passed (leak detection unavailable locally).
[Native CI run 51845733709](https://github.com/bhgv/flashVM/actions/runs/51845733709)
passed both specialized TypeName/domain-memory tests and the selected
SWF/AVM2/codecs/worker/channel/mutex regressions on Linux x86-64 and ARM64:
**399 passed, 16 skipped, zero failed out of 415** per architecture.
The verification branch has identical runtime and test source blobs.
[Bundled dependencies 51846424941](https://github.com/bhgv/flashVM/actions/runs/51846424941)
also passed Linux/Windows/macOS builds and startup and Android ARM64 compilation;
this is not runtime TypeName or Vector acceptance on those platforms.

## 0.2499 — R04: checked AVM2 domain memory

SWF 10 admits the ten ABC domain-memory instructions `li8/li16/li32/lf32/lf64`
and `si8/si16/si32/sf32/sf64`, with verified operands and the existing shared
interpreter/JIT C entry-point dispatch. [Activation memory operations](../src/avm2/domain_memory_ops.cpp)
coerce operands before resolving the current buffer, then check the full range
before touching it. Integer loads of 8/16 bits are unsigned; 32-bit loads are
signed. Floating access uses IEEE binary32/binary64. All instructions are
little-endian regardless of ByteArray.endian and never move its cursor.

[Domain binding](../src/avm2/domain_memory.cpp) provides ApplicationDomain.domainMemory
and MIN_DOMAIN_MEMORY_LENGTH (1024) for SWF 10. Until assignment, a domain uses
zero-filled private scratch memory; null unbinds the selected ByteArray.
The domain strongly roots the selected buffer; the reverse subscriptions
are weak. Length changes and zlib replacements are checked before publication.
A shared ApplicationDomain shares its buffer within its owner context.
Cross-context worker ByteArray sharing and atomic memory operations remain open.

[Domain-memory test](../tests/avm2_domain_memory.cpp) covers FWS/CWS, all ten
instructions, range/type failures, signedness and IEEE special values,
independent and explicitly shared domains, GC and weak subscriptions.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_domain_memory
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_domain_memory$' -V
```

[Native CI run 51843738081](https://github.com/bhgv/flashVM/actions/runs/51843738081)
verified Linux x86-64 and ARM64 before publication: 23 exact trace values,
FWS/CWS, 20 admission failures, 7 runtime faults per mode and domain isolation,
with native JIT and zero fallback. The selected SWF/AVM2/codecs/worker/channel/
mutex regressions on each architecture: **398 passed, 16 skipped, zero failed
out of 414**. After building matching test executables, reproduce them with:

```sh
ctest --test-dir build-r04 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_|.*worker.*|.*channel.*|.*mutex.*)' --output-on-failure
```

The temporary CI-only branch used the same runtime and test source blobs as
master `85cceeee`. The [bundled-dependencies run 51844531928](https://github.com/bhgv/flashVM/actions/runs/51844531928)
also passed Linux, Windows and macOS builds/startup and Android ARM64 compilation.
Windows, macOS and Android runtime tests of the new feature are not established. R04 remains open for Vector, generic types, Dictionary
and remaining AMF3 behavior. No full SWF 10 or later compatibility claim.

## 0.2498 — R01: worker cancellation portability

The preceding Bundled dependencies Windows build failed on the GCC-specific
`__ATOMIC_ACQUIRE` / `__ATOMIC_RELEASE` calls in the C worker implementation.
The new [platform flag](../ports/stop_flag.h) preserves acquire/release
semantics on GCC/Clang, uses [MSVC interlocked intrinsics](https://learn.microsoft.com/en-us/cpp/intrinsics/interlockedcompareexchange-intrinsic-functions)
on Microsoft targets, and does not acquire a second mutex when cancellation
is read under the channel mutex. The [private worker record](../src/capi/worker_state.h)
is separated from its [lifecycle implementation](../src/capi/worker_c.c).
No public ABI change; the interpreter and JIT share the existing cooperative
polling/cancellation mechanism.

[Worker channel test](../tests/worker_stop_channel.c): 16 repetitions of
send and recv in a waiting worker and before start (64 native threads).
Checks idempotent stop, actual cancellation exception, unchanged pending
queue size and cleanup of wait registrations. No channel close is used
to unblock the worker. The [worker cancellation reference](WORKER_CANCELLATION.md)
distinguishes the script wrapper from direct raw C blocking I/O.

```sh
cmake --build build-r03 --target flashvm_tests_worker_stop_channel
ctest --test-dir build-r03 -R '^flashvm_tests_worker_stop_channel$' -V
```

Linux x86-64 Release player-images, without StyxRPC: **397 passed,
16 skipped, zero failed out of 413** SWF/AVM2/codecs/worker/channel/mutex
tests, including the previous native JIT sign-extension test.
Bundled dependencies [51840668567](https://github.com/bhgv/flashVM/actions/runs/51840668567) subsequently passed Linux, Windows and macOS builds/startup and Android ARM64 compilation. This is build/startup evidence, not execution of worker tests on all four targets.

## 0.2497 — R03/R04: rendering hints and AVM2 sign extension

SWF 10 FileAttributes now retains UseDirectBlit (0x40) and UseGPU (0x20)
as hints, per the [SWF v10 specification, p. 60](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=60).
The [document reader](../src/swf/document.hpp) still rejects reserved bits and
rejects these hints in older containers. The [C metadata query](../src/swf/movieclip_timeline.cpp)
returns the same flags for a rooted or detached clip after GC. No GPU backend
is selected or implied; the current software path remains available.

AVM2 recognizes the Player 10 sign-extension instructions `sxi1` (0x50),
`sxi8` (0x51), and `sxi16` (0x52), as described by the
[ActionScript memory reference](https://airsdk.dev/reference/actionscript/3.0/avm2/intrinsics/memory/package-detail.html).
The [decoder](../src/avm2/instruction_decode.cpp) uses the declaring plan's
SWF version for admission; the verifier records a single input and signed
integer output. For now admission is restricted to the SWF 10+ profile;
exact player/catalogue version distinctions are not yet established.
The [scalar operation](../src/avm2/scalar.cpp) masks the low bits and
computes the signed value using defined unsigned arithmetic. Primitive and
authored-object coercion use the existing numeric path. Both execution
engines dispatch through the same C ABI [`fvm_abc_numeric`](../src/avm2/handlers.cpp#L99) in
[handlers.cpp](../src/avm2/handlers.cpp); JIT does not require separate
instruction implementations per processor.

The [fixture](../tests/avm2_swf10_scalar_hints.cpp) verifies 17 cases
including boundaries, discarded high bits and primitive conversion,
all four combinations of render hints, FWS and CWS, both modes and
root/detached execution after GC. 544 trace comparisons across 32 initializer
executions; native JIT runs must have no interpreter entry or fallback.
Nine invalid fixtures check old versions, reserved bits and underflow
with inspection and transactional root/detached imports.

Reproduce with the player-images build (same configuration as below):

```sh
cmake --build build-r03 --target flashvm_tests_avm2_swf10_scalar_hints
ctest --test-dir build-r03 -R '^flashvm_tests_avm2_swf10_scalar_hints$' -V
```

Linux x86-64 Release, player-images, no StyxRPC: **354 passed, 16 skipped,
zero failed out of 370** SWF/AVM2/codec tests.
Previous v0.2496 Bundled dependencies CI: Ubuntu, macOS and Android arm64
builds succeeded, Windows MSVC failed on GCC-specific atomics in
`worker_c.c` (job 160264903849). That portability failure is outstanding.
The documentation checker still reports pre-existing stale links outside
this change; unrelated automatic updates were omitted.

R03/R04 remain in progress. This implements sign extension, not domainMemory
loads/stores, Vector or their compiler lowering. Rendering hints are not a
claim of GPU acceleration. Linux x86-64 native JIT verified locally;
other architecture and player-version oracle testing remains outstanding.

## 0.2496 — R01/R02: declaring ABC plan version and regression audit

The [plan container version](../src/avm2/initializer.hpp#L414) is set by the
[parser](../src/swf/parser.cpp#L117), transferred to its [domain](../src/avm2/domain_resource.cpp#L99)
and retained in [worker copies](../src/avm2/worker_plans.cpp#L327).
The domain rejects unknown versions. This is a prerequisite for future
versioned class/API checks; the Player 10.0/10.1 catalogues are not yet added.
The [mixed version test](../tests/avm2_container_versions.cpp) loads SWF 9
and 10 in either order, checks independent plans after GC, and verifies JIT
entry statistics. The [worker test](../tests/avm2_worker_values.cpp) checks
the declaring version of the active worker plan; six variants, two versions
and both engines (24 local transport runs), with native entry and no fallback.

Extended Linux x86-64 Release player-images build, without StyxRPC:
**353 passed, 16 skipped, zero failed out of 369** SWF/AVM2/codec programs.
The first run revealed the missing skip rule for desktop toolbar without
external SWF/font and a stale expectation of unsupported child streams
(reproduced against the v0.2494 library). The updated test verifies root-only
muting, actual child PCM delivery and rejection of malformed child PCM.
The toolbar without fixtures is skipped, not counted as passed.

After the R03 player-images configuration:

```sh
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_avm2_container_versions flashvm_tests_avm2_worker_values \
  flashvm_tests_swf_muted_stream_import
ctest --test-dir build-r03 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_)' -j8 --output-on-failure
```

For the broad run, first build all matching test targets (or the full project).
The 16 skips reflect missing external SWFs, tooling or host capabilities.
Full multi-project build, physical devices, other ABIs, API catalogues and
R03 remain open.

## 0.2495 — first part of R03: DefineBitsJPEG4

R01 and R02 remain in progress; R03 has started. The shared
[parser](../src/swf/parser.cpp) and [AVM2 tag profile](../src/swf/avm2_profile.cpp)
admit tag 90 for SWF 10; the [bitmap decoder](../src/swf/bitmap.cpp) validates
the eight-byte header, offset and one exact zlib alpha stream after JPEG.
Embedded PNG/GIF use their own alpha, without a separate alpha stream.
A nonzero JPEG DeblockParam returns unsupported: the deblocking filter is
not implemented. For PNG/GIF the field does not apply.
AVM1 admission and the other new tags are unchanged.

The [JPEG4 test](../tests/image_codecs_swf_jpeg4.cpp) checks all truncated
resource prefixes, versions, budgets, JPEG/PNG/GIF, textured shape alpha
pixels, FWS/CWS, transactional import and JIT native entries without
fallback. Linux x86-64 player-images: JPEG4, JPEG2/3 and PNG/GIF all passed
(3/3). Physical devices, other ABIs and nonzero JPEG deblocking are unverified.

```sh
cmake -S flashVM -B build-r03 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_image_codecs_swf_jpeg4 flashvm_tests_image_codecs_swf_jpeg \
  flashvm_tests_image_codecs_swf_png_gif
ctest --test-dir build-r03 -R '^flashvm_tests_image_codecs_swf_(jpeg4|jpeg|png_gif)$' --output-on-failure
```

## 0.2494 — initial audit and version admission

Base: master 2fc97b47e8679bb49da50e1f94a81cd20dce3b7f.

| Series | Status | Evidence / remaining work |
| --- | --- | --- |
| R01 | In progress | Initial Linux x86-64 Release player-jit build identified stale shape-reader test calls after the SWF version parameter was introduced. Pass the original SWF 8 version explicitly to preserve the reserved-bit tests. Full baseline and other ABIs/physical devices still need a clean run. |
| R02 | In progress | AVM2 SWF 10 accepts the existing checked ABC and tag profile without requiring a Shape4 winding flag; AVM1 admission remains unchanged. Future container versions are unsupported before decompression. Versioned Player 10.0/10.1 API catalogues, domain version gates and mixed-version libraries remain open. |
| R03–R25 | Open | See the roadmap. No full SWF 10, SWF 13, Stage3D or Player 13 compatibility claim. |

The [SWF parser](../src/swf/parser.cpp) now separates the AVM2 and AVM1
admission boundaries. An accepted file still requires the existing ABC
verification and tag admission: changing the header is not a feature test.
The [ABC playback test](../tests/avm2_abc.cpp) exercises both SWF 9 and 10
with FWS/CWS, a detached movie, reload, invalid ABC and an instruction budget.
The [scalar test](../tests/avm2_scalar.cpp) checks 86 trace values for each
version, malformed methods, rejection of future versions, and native-entry
statistics. It passed in both interpreter and real native JIT on Linux x86-64,
with zero JIT fallback. The [AVM1 timeline test](../tests/swf_movieclip_timeline.cpp)
preserves rejection of an ordinary SWF 10 AVM1 movie.

Reproduction from the repository root, with CMake and Ninja installed:

```sh
cmake -S flashVM -B build-r02 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-r02 --parallel 8 --target \
  flashvm_tests_avm2_scalar flashvm_tests_avm2_abc \
  flashvm_tests_swf_movieclip_timeline flashvm_tests_swf_bitmap_allocation \
  flashvm_tests_swf_shape4_errors
ctest --test-dir build-r02 -R '^flashvm_tests_(avm2_scalar|avm2_abc|swf_movieclip_timeline|swf_bitmap_allocation|swf_shape4_errors)$' --output-on-failure
```

All five selected tests passed. All 30 modified ABC and shape-test
programs were also built and passed (31 unique programs with the AVM1 timeline).
The documentation checker found stale anchors from earlier changes; the
unrelated bulk refresh is deferred to a separate change. This headless build excludes image codecs,
media and fonts; it is not a physical device or GPU validation.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_abc_numeric` | function | [src/avm2/handlers.cpp:99](../src/avm2/handlers.cpp#L99) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `fvm_scene3d_clip_get_pose` | function | [include/flashvm/scene3d.h:134](../include/flashvm/scene3d.h#L134) |
| `fvm_scene3d_clip_relative_pose` | function | [include/flashvm/scene3d.h:362](../include/flashvm/scene3d.h#L362) |
| `fvm_scene3d_clip_set_pose` | function | [include/flashvm/scene3d.h:126](../include/flashvm/scene3d.h#L126) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_world_pose` | function | [include/flashvm/scene3d.h:148](../include/flashvm/scene3d.h#L148) |
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:77](../include/flashvm/scene3d.h#L77) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:70](../include/flashvm/scene3d.h#L70) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:87](../include/flashvm/scene3d.h#L87) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
 -V
```

Acceptance: pending full branch verification.

This is a common native building block for GraphicsPath; the ActionScript object, its live property accessors, drawGraphicsData/GraphicsTrianglePath and IGraphicsData remain open. No SWF 13 admission.

## 0.2529 — R07 · Graphics selector class tokens and versioned definitions

[Native option classes](AVM2_SWF10_GRAPHICS_OPTIONS.md): GraphicsPathCommand, GraphicsPathWinding, TriangleCulling from SWF 10. The shared option table uses the C ABI path selector values; constants are own non-enumerable fixed members. Native class tokens support direct and reflective name resolution, immutable constants, and use by the existing drawPath/drawTriangles bridges. The shared SWF-level gate now covers both static ABC admission and reflective definitions for the SWF 10 vector, geometry and Graphics option classes.

[SWF 10 fixture](../tests/fixtures/avm2/graphics_options/GraphicsOptionsMovie.as), [dynamic SWF 9 gate](../tests/fixtures/avm2/graphics_options_gate/GraphicsOptionsGateMovie.as), [static SWF 9 gate](../tests/fixtures/avm2/graphics_options_static_gate/GraphicsOptionsStaticGateMovie.as), [AS3 tutorial](../examples/actionscript/swf10_graphics_options/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_options_admission flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/graphics_options/GraphicsOptionsMovie.as
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51896134908), Linux x86-64 and ARM64, per architecture: 11 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 452 broad (431 passed, 21 skipped), 274 raster/geometry (273 passed, one real SWF runner separately exercised), 19 C ABI/tutorial and two headless minimal checks. 111 successful real-movie interpreter/JIT pairs (97 timeline, 6 input, 4 spatial raster, 4 Graphics path/triangle raster, including repeated examples); two SWF 9 static option-admission pairs and two SWF 13 pairs explicitly rejected before trace. Dynamic SWF 9 reflective rejection and the SWF 10 option fixture exercised both engines and two independent compiler settings.

No SWF 13 CUBIC_CURVE_TO class constant or playback admission yet. Typed instances of these option classes and complete historical class reflection/constructor behavior, GraphicsPath/GraphicsTrianglePath and IGraphicsData objects, perspective textured geometry and mixed Loader admission remain open.

## 0.2528 — R07 · Retained Graphics.drawTriangles

[AS3 drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.md) is admitted from SWF 10 using one native method table and [shared C ABI](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.md) for both execution modes and hosts. Typed vertices, indices and UV/UVT are checked and copied against VM work limits; culling occurs in local geometry, empty indices draw nothing, invalid input does not publish partially. Native retained parts store a flattened numeric mesh and a silhouette outline, keep the current bitmap live, reconstruct the affine device mesh without re-culling, and use the same raster for direct and detached output.

[Real SWF 10 fixture](../tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as), [SWF 9 reflection gate](../tests/fixtures/avm2/graphics_triangles_gate/GraphicsTrianglesGateMovie.as), [direct/recorded pixel runner](../tests/avm2_graphics_triangles_render.cpp), [AS3 tutorial](../examples/actionscript/swf10_graphics_triangles/README.md), [C89 retained tutorial](../examples/embedding/graphics_triangles/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_triangles_render flashvm_examples_embedding_graphics_triangles_main
ctest --test-dir build-r04 -R '^flashvm_examples_embedding_graphics_triangles_main$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_triangles_render flashVM/tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51894987673), on Linux x86-64 and ARM64, per architecture: 11 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 451 broad (431 passed, 20 skipped), 274 raster/geometry (273 passed, one real SWF runner separately exercised), 19 C ABI/tutorial and two headless minimal checks. 103 successful real-movie interpreter/JIT pairs (89 timeline incl. two repeated tutorial pairs, 6 input, 4 spatial raster, 4 GraphicsPath/Triangles raster); two SWF 13 pairs explicitly rejected. Actual SWF 10 triangle pixels match 10 independent probes at two host views and direct/recorded RGBA after GC; both compiler settings give five native JIT entries, zero fallback. Actual SWF 9 excludes the method. The [short gate](https://github.com/bhgv/flashVM/actions/runs/51894696326) also succeeded. C89 tutorial prints both 1 1, culled 0 1, preserved 1 in graphics and minimal builds.

Remaining: GraphicsPath/GraphicsTrianglePath and IGraphicsData, class constants, AA, explicit gradient UV, world perspective textured triangles, exact coverage/overlap semantics with vector sink and masks/filters, mixed Loader and historical input error oracle. Solid perspective/sink and bitmap/gradient without UV use an outline fallback. This is display-list Graphics, not Stage3D; playback admission remains SWF 10.

## 0.2527 — R07 · Affine copy and detached mesh replay

[Affine C ABI](FVM_GRAPHICS_MESH_COPY_AFFINE.md) copies transformed geometry while retaining UVT, indices and original surviving order; local culling is not reapplied after reflection. [Detached recording C entry](FVM_MOVIE_RASTER_MESH.md) owns the mesh and copied texture, counts it against the existing recording budget and uses the same native mesh raster during replay, including cropped/tile-local integer origin. Outlines serve bounds/measurement only; a mesh declines the existing outline-only cache key and solid-only preview.

[Numeric and detached pixel test](../tests/avm2_graphics_mesh_record.cpp), [C89 affine tutorial](../examples/embedding/graphics_mesh_transform/README.md), [C++98 recording tutorial](../examples/embedding/graphics_mesh_record/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh_record flashvm_examples_embedding_graphics_mesh_transform_main flashvm_examples_embedding_graphics_mesh_record_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_mesh_record|flashvm_examples_embedding_graphics_mesh_(transform|record)_main)$' -V
```

Acceptance: [full CI](https://github.com/bhgv/flashVM/actions/runs/51894173691) succeeded on Linux x86-64 and ARM64: 11 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform, 450 broad (431 passed, 19 skipped), 274 raster/geometry (273 passed, one real SWF runner separately exercised), 18 C ABI/tutorial checks per architecture. 95 real movie interpreter/JIT pairs (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath rendering) completed; two SWF 13 pairs still explicitly rejected. [Separate graphics/minimal gate](https://github.com/bhgv/flashVM/actions/runs/51893582847) also passed. Affine C89 example reports area -16 and sample 0.25/0.25; C++98 example reports detached red/green after releasing sources. Native recording verifies direct/replay equality, mirrored UV, UVT, crop offset and invalid admission.

No retained AS3 mesh or drawTriangles is published by this slice. No perspective world mesh projection, AA, Stage3D, GPU, cache-key or exact historical malformed-input oracle. Copy budget is checked on capture; clipped work and graphics availability are checked on replay. The existing recording's normal clear/error semantics are unchanged. Earlier R06/R07 outstanding work remains open.

## 0.2526 — R07 · Reference UV/UVT triangle raster

[Mesh raster C ABI](FVM_GRAPHICS_MESH_DRAW.md) uses pixel-center top-left coverage for both orientations and the existing texture sampler and straight RGBA compositor. Optional normalized UV/UVT, wrapping, edge extension, nearest and alpha-aware bilinear filtering, channel multiply/add. Preflight bounded clipped work; publish only active bytes after the complete draw, preserving stride padding and aliasing semantics.

[Pixel regression](../tests/avm2_graphics_mesh_draw.cpp), [C89 texture tutorial](../examples/embedding/graphics_mesh_draw/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh_draw flashvm_examples_embedding_graphics_mesh_draw_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_mesh_draw|flashvm_examples_embedding_graphics_mesh_draw_main)$' -V
```

Acceptance: [GitHub Actions 51892654992](https://github.com/bhgv/flashVM/actions/runs/51892654992) and [graphics/minimal gates 51892363046](https://github.com/bhgv/flashVM/actions/runs/51892363046), Linux x86-64 and ARM64. Per architecture, player-images: 10 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform/color/C, 449 broad SWF/AVM2/worker (430 passed, 19 explicitly skipped, 0 failed), 274 raster/path/mask/viewport (273 passed, one source-built runner skipped in CTest and executed separately) and 16 C ABI/tutorial checks. 95 interpreter/JIT pairs (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath raster); two SWF 13 admission rejection pairs, not playback. Analytic mesh checks: two opposite-winding triangles with shared diagonal, overlap alpha, atomic work limit, padding, affine UV quadrants, UVT, aliased texture, negative clipping, repeat, alpha-aware filtering and invalid style/UV. C89 tutorial prints quad red green blue yellow; budget 31 preserves 16 pixels. Separate minimal profile passes no-graphics validation and unchanged surface check. Relative links and line anchors checked in 12 changed reference/tutorial pages. Skips are not counted as passes.

This is a device-space reference C ABI, not retained AS3 drawTriangles or Stage3D; no world projection, gradient, stroke, mask integration or edge AA. No-graphics returns UNSUPPORTED after validation. Near-degenerate coverage and historical error behavior are not certified. Earlier open R06 and R07 gates remain open.

## 0.2525 — R07 · Numeric triangle mesh and UVT

[Mesh C ABI](FVM_GRAPHICS_MESH_BUILD.md) copies bounded indexed or consecutive triangles with optional normalized UV/UVT, validates every input before publication and preserves order of surviving source triangles. [Sample C ABI](FVM_GRAPHICS_MESH_SAMPLE.md) checks inclusive coverage and calculates affine UV or perspective-correct UVT; [outline C ABI](FVM_GRAPHICS_MESH_OUTLINE.md) returns equally oriented contours for a nonzero solid union. These functions are context/backend independent and intended for the shared native bridge.

[Numeric test](../tests/avm2_graphics_mesh.cpp), [C89 tutorial](../examples/embedding/graphics_mesh/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_graphics_mesh$' -V
```

Acceptance: [GitHub Actions 51891623100](https://github.com/bhgv/flashVM/actions/runs/51891623100), Linux x86-64 and ARM64, player-images. Per architecture: 9 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform/color/C, 448 broad SWF/AVM2/worker (429 passed, 19 explicitly skipped, 0 failed), 274 raster/path/mask/viewport (273 passed, one source-built runner skipped in CTest and executed separately) and 15 C ABI/tutorial checks. 95 interpreter/JIT pairs (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath raster); two SWF 13 admission rejection pairs, not playback. Each GraphicsPath JIT pixel run had 6 native entries. Mesh grid oracle tests 338 sample points across both orientations; C89 tutorial prints triangles 2, second area -100, uvt 0.190476 0.571429 2.100000, union 1 1, culled 1. Checked relative links and line anchors in 10 changed reference/tutorial pages. Skips are not counted as passes.

This slice does not publish AS3 drawTriangles, GraphicsTrianglePath, IGraphicsData or textured rasterization. Positive T, exact counts, coordinate bounds and degenerate handling are numeric safety policies; historical malformed-stream behavior and exact near-degenerate predicates remain open. R06 perspective strokes/bitmap/gradient/text, Stage3D and earlier outstanding gates remain open.

## 0.2524 — R07 · Typed Graphics path and winding

[Numeric C ABI](FVM_GRAPHICS_PATH_BUILD.md), [retained C ABI](FVM_GRAPHICS_CLIP_DRAW_PATH.md), [AS3 method and reflection](AVM2_GRAPHICS_DRAWPATH.md). Decode and copy typed paths through the existing retained pen, use the same method table for call and reflection, preserve the cursor on malformed input. SWF 10 drawPath uses evenOdd or nonZero; SWF 13 cubic selector and pen have a C ABI path, but actual SWF 13 playback remains beyond the current admission ceiling.

[Numeric test](../tests/avm2_graphics_path.cpp), [pixel test](../tests/avm2_graphics_path_render.cpp), [AS3 tutorial](../examples/actionscript/swf10_graphics_path/README.md), [C89 tutorial](../examples/embedding/graphics_path/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_path flashvm_tests_avm2_graphics_path_render
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_graphics_path$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_graphics_path_render flashVM/tests/fixtures/avm2/graphics_path/GraphicsPathMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_graphics_path_render --expect-unsupported --swf-version 13 \
  flashVM/tests/fixtures/avm2/graphics_path_cubic/GraphicsPathCubicMovie.as
```

Acceptance: [GitHub Actions 51890691755](https://github.com/bhgv/flashVM/actions/runs/51890691755), Linux x86-64 and ARM64, player-images. Per architecture: 8 early numeric/C ABI, 43 focused AVM2, 6 legacy Transform/color/C, 447 broad SWF/AVM2/worker tests (428 passed, 19 explicitly skipped, 0 failed), 274 raster/path/mask/viewport (273 passed, one source-built runner skipped in CTest and executed separately) and 14 C ABI/tutorial checks. 95 pairs interpreter/JIT (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath raster); two independent compilations of the real SWF 13 movie rejected in both modes with UNSUPPORTED, not playback. Each GraphicsPath JIT pixel run had 6 native entries and zero fallback. Twelve analytic pixel probes for two device views, full direct vs detached RGBA equality after GC. C89 tutorial prints commands 10, evenOdd 1 0, nonZero 1 1, preserved 1, cubic 1 0 1 0. Checked 12 reference and tutorial pages, source anchors, historical tail. Skips are not counted as passes.

Separate retained parts across calls, GraphicsPathCommand/GraphicsPathWinding class tokens, GraphicsPath and IGraphicsData objects, drawGraphicsData, drawTriangles, UVT, mixed Loader and historical error oracle remain open. R06 perspective strokes/bitmap/gradient/text and Stage3D remain open. SWF 13 fixture checks admission rejection until R11; do not count as playback.

## 0.2523 — R06 · Actual perspective solid-fill raster

The [device projection C ABI](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md) moves the host affine into homogeneous numerators before division. [Rendering](AVM2_SPATIAL_RENDER.md) snapshots world/camera per node and uses the same numeric path for direct raster, detached recording, geometric mask, scrollRect and background. Flat chains retain the previous route; the affine preview cache is not used for a spatial fill.

[Pixel test](../tests/avm2_scene3d_render.cpp), [SWF10 fixture](../tests/fixtures/avm2/spatial_render/SpatialRenderMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_render/README.md), [C89 tutorial](../examples/embedding/scene3d_path_device/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_render flashVM/tests/fixtures/avm2/spatial_render/SpatialRenderMovie.as
```

Acceptance: [GitHub Actions 51888932145](https://github.com/bhgv/flashVM/actions/runs/51888932145), Linux x86-64 and ARM64, player-images. Per architecture: 7 early geometry, 43 focused AVM2, 6 legacy Transform/color/C tests, 445 SWF/AVM2/worker tests (427 passed, 18 explicitly skipped with code 77, 0 failed), 272 raster/path/mask/viewport and 13 C ABI/tutorial tests. 89 interpreter/JIT pairs (79 timeline, 6 input, 4 raster); every JIT raster run had 14 native entries without fallback. 14 analytic pixel probes for two host views and full RGBA equality of direct and recorded surfaces cover tilt, curve, eye crossing, hidden plane, mask, scrollRect, opaque background and flat sibling. C89 tutorial checked 6 vertices, bounds 10.000 8.000 13.000 14.000 and hit 1. Checked 26 reference/tutorial pages, history and commands. Skips are not counted as passes.

Perspective strokes, textures, gradients, text, BitmapData.draw, spatial Scale9, drag, special button state, mixed Loader and Stage3D/AGAL remain open. Dimensionless path sink capture returns UNSUPPORTED for a spatial node.

## 0.2522 — R06 · Projective fill geometry

The [C ABI](FVM_SCENE3D_PROJECT_FILL_PATH.md) accepts local paths with straight, quadratic and cubic segments, clips before perspective division and returns an independently owned Stage path. Adaptive de Casteljau subdivision is bounded by tolerance and work. The caller retains the fill rule; errors leave the input path and output slot unchanged.

[Regression](../tests/avm2_scene3d_path.cpp), [C89 tutorial](../examples/embedding/scene3d_path/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_path
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_path$' -V
```

Acceptance: [GitHub Actions 51887535883](https://github.com/bhgv/flashVM/actions/runs/51887535883), Linux x86-64 and ARM64, player-images profile. Per architecture: independent 851-point rectangle and 2004-sample reflected Bezier oracles plus eye-crossing curves, winding, budget and failure atomicity. 7 early geometry, 43 focused AVM2, 6 legacy Transform/color/C tests, 444 SWF/AVM2/worker tests (427 passed, 17 skipped with code 77, 0 failed), 272 raster/path/mask/viewport and 12 C ABI/tutorial tests. 85 interpreter/JIT pairs (79 timeline, 6 input); checked 13- and 1444-line numeric traces and 6 changed reference/tutorial pages. Tutorial checked 6 vertices, bounds 1.500 -1.000 3.000 1.000 and hit 1.

This is numeric fill geometry, not yet integrated display-list perspective rendering, textures, strokes or Stage3D.

## 0.2521 — R06 · Actual spatial AVM2 pointer input

The [own shape C ABI](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) and [local pointer C ABI](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md) reuse common numeric and geometric operations. [AS3 target selection](AVM2_SPATIAL_INPUT.md) admits spatial paths, masks, ancestor viewports and hitArea in painter order. MouseEvent.localX/Y and SWF10+ mouseX/Y account for camera; getObjectsUnderPoint uses the same geometry. Flat chains, SWF9 old properties and AVM1 route are retained. For flat input, also fix ancestor viewport admission without a sibling mask.

[Native regression](../tests/avm2_scene3d_hit.cpp), [actual input runner](../tests/avm2_scene3d_input.cpp), [SWF10 AS3](../tests/fixtures/avm2/spatial_input/SpatialInputMovie.as), [SWF9 AS3](../tests/fixtures/avm2/spatial_input/FlatInputMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_input/README.md), [C89 tutorial](../examples/embedding/scene3d_input/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_hit flashvm_tests_avm2_scene3d_input
ctest --test-dir build-r04 -V -R '^flashvm_tests_avm2_scene3d_hit$'
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_input flashVM/tests/fixtures/avm2/spatial_input/SpatialInputMovie.as \
  flashVM/examples/actionscript/swf10_spatial_input/SpatialInputTutorial.as
```

Acceptance: [GitHub Actions 51887049257](https://github.com/bhgv/flashVM/actions/runs/51887049257), Linux x86-64 and ARM64, player-images profile. Per architecture: 6 early geometry, 42 focused AVM2, 6 legacy Transform/color/C tests, 443 SWF/AVM2/worker tests (426 passed, 17 skipped with code 77, 0 failed), 271 raster/path/mask/viewport and 11 C ABI/tutorial tests. 79 interpreter/JIT timeline pairs and 6 actual SWF10/SWF9 input/tutorial pairs (both ASC variants); JIT had 25–28 native entries for each input test with no interpreter fallback. Independent displayobject_z (13 lines) and perspective_projection (1444 lines) traces matched within 1e-6. Checked 26 changed reference/tutorial pages, history and commands. Skipped external fixtures are not counted as passed.

Perspective rendering, spatial drag, special button state, exact bitmap/text picking, Scale9, screen-dependent strokes and mixed Loader versions remain open. Testing uses actual native host events, not physical devices.

## 0.2520 — R06 · Homogeneous rectangle clipping

The [numeric C ABI](FVM_SCENE3D_CLIP_RECT.md) clips a local z=0 rectangle before perspective division against positive depth W+Z/focal and four Stage edges. Returns up to nine vertices with local_x/y, stage_x/y and depth. Preserves local winding, accepts degenerate/empty geometry, and needs no allocation or context. Numerically unsafe results preserve out. This prepares a shared rendering API without changing original point queries or the rasterizer.

[Native regression](../tests/avm2_scene3d_clip_rect.cpp), [C89 tutorial](../examples/embedding/scene3d_clip_rect/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_clip_rect
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_clip_rect$' -V
```

**Acceptance:** [GitHub Actions 51885077919](https://github.com/bhgv/flashVM/actions/runs/51885077919) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 6 early numeric/C ABI checks, 42 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 442 broad AVM2/SWF/worker/channel/mutex tests (426 passed, 16 skipped by profile, 0 failed), 271 shape/path/mask/viewport/stroke/raster tests (all passed) and 10 C ABI and embedding tutorial checks. The new native clipping regression checks a 2491-point independent membership grid, the nine-vertex maximum, near-eye/viewport intersections, degenerate/empty output and failure-atomic validation. The C89 tutorial prints six vertices and Stage bounds (1.500, -1.000, 3.000, 1.000). All 79 interpreter/JIT pairs passed; every JIT run had nonzero native entries. Original Copy2D/Copy3D 13 lines and full perspective_projection 1444 lines, both ASC settings and engines, finite tolerance 1e-6. Relative links and line anchors checked in 8 changed reference/tutorial pages. Hardware rendering and other profiles are not certified.

The API is not yet wired into drawing, arbitrary target bounds, masks or actual input. The caller selects the eye threshold; equivalence to the Adobe Player eye boundary is not certified.

## 0.2519 — R06 · Projected Stage bounds

The [shared C ABI](FVM_SCENE3D_CLIP_STAGE_BOUNDS.md) projects local envelopes of the clip and each spatial descendant separately. The [forward numeric rectangle bound](FVM_SCENE3D_PROJECT_BOUNDS.md) accepts visible edge-on planes. SWF10+ [getBounds(stage), getRect(stage), hitTestPoint(false) and hitTestObject](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md) use the common host/interpreter/JIT implementation. Flat chains, SWF9 and AVM1 retain their former path. Empty/hidden geometry publishes zeros, eye crossing is an error, and failed C ABI calls preserve outputs.

[Native regression](../tests/avm2_scene3d_bounds.cpp), [AS3 test](../tests/fixtures/avm2/swf10/SpatialBoundsMovie.as), [C89 tutorial](../examples/embedding/scene3d_bounds/README.md), [AS3 tutorial](../examples/actionscript/swf10_spatial_bounds/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_bounds flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_bounds$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialBoundsMovie.as \
  flashVM/examples/actionscript/swf10_spatial_bounds/SpatialBoundsTutorial.as
```

**Acceptance:** [GitHub Actions 51884270588](https://github.com/bhgv/flashVM/actions/runs/51884270588) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 5 early numeric/C ABI checks, 41 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 441 broad AVM2/SWF/worker/channel/mutex tests (425 passed, 16 skipped by profile, 0 failed), 271 shape/path/mask/viewport/stroke/raster tests (all passed) and 9 C ABI and embedding tutorial checks. 79 interpreter/JIT pairs, every JIT run had nonzero native entries. Original Copy2D/Copy3D 13 lines and full perspective_projection 1444 lines, both ASC settings and engines, finite tolerance 1e-6. New C89 tutorial prints projected (160.000, 210.000, 210.000, 260.000) and flat (220.000, 270.000, 320.000, 370.000) edges. Relative links and line anchors checked in 28 changed reference/tutorial pages. Hardware rendering and other profiles are not certified.

Curve and stroke local rectangles give conservative envelopes, not exact raster bounds. Arbitrary target spaces, eye/viewport clipping, Scale9, screen-dependent strokes, masks for exact visible bounds, rasterization and input remain open.

## 0.2518 — R06 · Spatial shape point admission

[hitTestPoint(x,y,true)](AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) in SWF 10+ calls a [shared C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.md). Each spatial node is tested in its own local plane; keep the former 2D path, SWF9 and AVM1. Fills, ordinary positive-width strokes, mask admission and scrollRect share the projection. A hidden local plane does not preclude independently transformed descendants. The C ABI preserves output on errors. Complex functions are shared by interpreter, JIT and host.

[Native regression](../tests/avm2_scene3d_hit.cpp), [AS3 fixture](../tests/fixtures/avm2/swf10/SpatialShapeMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_hit/README.md), [C89 tutorial](../examples/embedding/scene3d_hit/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_hit flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_hit$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialShapeMovie.as \
  flashVM/examples/actionscript/swf10_spatial_hit/SpatialHitTutorial.as
```

**Acceptance:** [GitHub Actions 51883052663](https://github.com/bhgv/flashVM/actions/runs/51883052663) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 4 early numeric/C ABI checks, 40 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 440 broad AVM2/SWF/worker/channel/mutex tests (424 passed, 16 skipped by profile, 0 failed), 271 shape/path/mask/viewport/stroke/raster tests (all passed) and 8 C ABI and embedding tutorial checks. 74 ASC compilations and 75 interpreter/JIT pairs, every JIT run had nonzero native entries. Original Copy2D/Copy3D 13 lines and full perspective_projection 1444 lines, both ASC settings and engines, finite tolerance 1e-6. Links and anchors checked in 22 reference/tutorial pages; corrected older line anchors for frame blocks, initializers, scene controls and stroke styles. Hardware rendering and other profiles are not certified.

Hairline, pixelHinting and non-normal strokes temporarily retain affine testing. shapeFlag=false, hitTestObject, spatial Scale9, object bounds, raster, special text/bitmap hits and actual input remain open. The analytic trace suite does not certify full Player compatibility.

## 0.2517 — R06 · Prepared plane projection and bounds

Four new C89 [prepared plane](FVM_SCENE3D_PLANE_PREPARE.md) operations reuse the numeric projection layer: preparation, forward and inverse point mapping, and bounds of a wholly visible rectangle. No world or camera pointer is retained; four independent double rows retain separate W and Z/focal for eye proximity checks. A collapsed Z axis is allowed; a plane through the eye is rejected. All outputs are unchanged on failure. The original xyz point API and its computation order are unchanged.

[Native regression](../tests/avm2_scene3d_plane.cpp), [C89 tutorial](../examples/embedding/scene3d_plane/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_plane flashvm_tests_avm2_scene3d_math
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_(plane|math)$' -V
```

**Acceptance:** [GitHub Actions 51881472636](https://github.com/bhgv/flashVM/actions/runs/51881472636) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 3 early numeric/C ABI checks, 39 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 439 broad AVM2/SWF/worker/channel/mutex tests (423 passed, 16 skipped by profile, 0 failed), 7 C ABI and embedding tutorial checks. The new C tutorial produced bounds (160.000, 204.545, 200.000, 235.000), Stage point (176.923, 217.308) and local (40.000, 20.000). 70 ASC compilations, 71 interpreter/JIT pairs with nonzero native entries in every JIT run. Original Copy2D/Copy3D 13 lines and full perspective_projection 1444 lines, both ASC settings and engines, finite tolerance 1e-6. Links and line anchors checked in 16 reference/tutorial pages. Hardware rendering and other profiles are not certified.

These are numeric rectangle bounds, not arbitrary object or subtree bounds. Polygon clipping, rasterization, masks, actual shape hits and input are not implemented in this series.

## 0.2516 — R06 · Projected display coordinate queries

The [projection-state C ABI](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) samples world transform and nearest camera in the same live traversal, retaining scrollRect offsets. A no-callback pose probe preserves the exact original double affine path for an entirely flat chain. [DisplayObject.localToGlobal/globalToLocal](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) use the shared numeric projection and inverse in SWF 10; the new local3DToGlobal/globalToLocal3D methods are version gated at direct, dynamic and bound method dispatch. No pose promotion or camera mutation during the query. A failed numeric point projection or inverse uses NaN x/y.

[Native regression](../tests/avm2_scene3d_points.cpp), [AS3 fixture](../tests/fixtures/avm2/swf10/SpatialPointMovie.as), [SWF9 gate](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md), [C89 tutorial](../examples/embedding/scene3d_points/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_points flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_points$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialPointMovie.as \
  flashVM/examples/actionscript/swf10_spatial_points/SpatialPointTutorial.as
```

**Acceptance:** [GitHub Actions 51880479794](https://github.com/bhgv/flashVM/actions/runs/51880479794) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 38 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 438 broad AVM2/SWF/worker/channel/mutex tests (422 passed, 16 skipped by profile, 0 failed), 6 C ABI and embedding tutorial checks. 70 independent ASC compilations (optimized/unoptimized), 71 interpreter/JIT pairs with nonzero native entries in every JIT run. Original Copy2D and Copy3D: 13 trace lines; full `perspective_projection`: 1444 lines, both ASC settings and both engines, finite numerical tolerance 1e-6. Relative links and line anchors checked in 38 changed reference/tutorial pages. Hardware rendering and other build profiles are not certified by this run.

Projection is verified against analytic values and round trips, not the original Flash numerical trace for arbitrary 3D queries. Detached camera defaults and invalid intersections remain provisional. Raster, projected bounds, hit testing, masks and mouse/drag input integration remain open.

## 0.2515 — R06 · Atomic whole spatial Transform copy

[DisplayObject.transform](AVM2_DISPLAYOBJECT_TRANSFORM.md) from SWF 10 uses the new [copy C ABI](FVM_SCENE3D_CLIP_COPY_TRANSFORM.md) shared by interpreter and JIT. Retain the old SWF 9/AVM1 route. Matrix (including signed scale and authored angle state), affine and local color are copied into an independent destination; a 2D source clears the previous spatial pose. Destination children, parent and local camera are unchanged. Self-assignment retains the live Matrix3D. The shared transaction restores both maps on allocation failure and detaches the old reverse edge only after the final pose publication succeeds. Source getters may run script before the transaction; explicit side effects are retained.

[Native regression](../tests/avm2_scene3d_copy.cpp) tests both allocation sweeps, GC, independence, context isolation and getter exceptions. [AS3 SWF 10](../tests/fixtures/avm2/swf10/SpatialTransformCopyMovie.as), [shared SWF 9/10 2D movie](../tests/fixtures/avm2/swf9_spatial_gate/FlatTransformCopyMovie.as), [AS3 tutorial](../examples/actionscript/swf10_spatial_copy/README.md), [C89 tutorial](../examples/embedding/scene3d_copy/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_copy flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_copy$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTransformCopyMovie.as \
  flashVM/examples/actionscript/swf10_spatial_copy/SpatialCopyTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_transform_copy_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
```

**Acceptance:** [GitHub Actions 51878674863](https://github.com/bhgv/flashVM/actions/runs/51878674863) passed on Linux x86-64 and ARM64, profile `player-images`. On **each** architecture: 37 focused AVM2/spatial tests, 6 legacy Transform/C regressions, 437 broad AVM2/SWF/worker/channel/mutex tests (421 passed, 16 skipped by profile, 0 failed), 5 C ABI and embedding tutorial checks. 66 independent ASC compilations (including optimized/unoptimized), 67 interpreter/JIT pairs with nonzero native entries in every JIT run. Original `geom_transform` Copy2D and Copy3D: 13 trace lines; full `perspective_projection`: 1444 lines, both ASC settings and both engines, finite numerical tolerance 1e-6. Relative links and line anchors checked in 24 changed reference/tutorial pages. Hardware rendering and other build profiles are not certified by this run.

Independent Copy2D/Copy3D reference confirms numeric matrix copying, **not all of geom_transform**. Preserving destination camera is the current chosen policy pending additional Flash evidence. Point projection, inverse conversion, projected rendering, bounds, masks, hit testing and Stage3D remain open.

## 0.2514 — R06 · Attached perspective camera

[Transform.perspectiveProjection](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) uses five new C89 functions in both engines. Assignment copies numeric settings; distinct read proxies share one target. Stage and context document root have separate implicit cameras; ordinary clips without a local assignment return null. An old proxy does not recreate a cleared camera; a new assignment is visible through it. Assignment does not promote the affine matrix. C outputs are caller-owned; atomic publication and GC are exercised with allocation failures. Fix native Stage recognition in the shared Transform adapter. Complex angle/focal arithmetic and nearest-camera search live in the C API, not duplicated in JIT.

[Native regression](../tests/avm2_scene3d_projection.cpp), [source movie](../tests/fixtures/avm2/swf10/AttachedProjectionMovie.as), [AS3 tutorial](../examples/actionscript/swf10_attached_projection/README.md), [C89 tutorial](../examples/embedding/scene3d_projection/README.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_projection flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_projection$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/AttachedProjectionMovie.as \
  flashVM/examples/actionscript/swf10_attached_projection/ProjectionTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_perspective_projection_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
```

Acceptance: [GitHub Actions 51876279928](https://github.com/bhgv/flashVM/actions/runs/51876279928) on Linux x86-64 and ARM64, **per architecture**: 36 focused native tests; broad 420 passed, 16 skipped, 0 failed out of 436 (skips are the previously documented profile exclusions); 56 labeled ASC compilations and 57 interpreter/native-JIT pairs (including a native timeline smoke); actual native entries with zero unexpected interpreter fallback. The unchanged Ruffle `perspective_projection` test source and its entire 1444-line expected stream at revision `02ba23c03a2c777d05ccc74af0cd5d733a23aebd` matched both ASC settings and both engines, on both architectures. This opt-in comparator preserves line count, nonnumeric text and punctuation exactly; finite numbers use relative/absolute tolerance 1e-6. All four C89 ABI/tutorial checks passed, and 33 changed reference/tutorial pages passed relative path and line-anchor checks. Supplementary legacy Transform checks: [GitHub Actions 51876792170](https://github.com/bhgv/flashVM/actions/runs/51876792170) — six per architecture (matrix/color, allocation rollback and legacy C ABI).

Exact Flash resize/noScale and nonfinite edge cases remain open; finite validation is also applied to standalone cameras. This is not a full Flash compatibility claim. Whole-Transform copy, projected coordinate conversion, rasterization, bounds, masks, hit testing and Stage3D remain open.

## 0.2513 — R06 · Bidirectional spatial scale and rotation

[DisplayObject spatial scalars](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md)
use the C89 [scale read](FVM_SCENE3D_CLIP_GET_SCALE.md),
[scale write](FVM_SCENE3D_CLIP_SET_SCALE.md),
[rotation read](FVM_SCENE3D_CLIP_GET_ROTATION.md) and
[rotation write](FVM_SCENE3D_CLIP_SET_ROTATION.md) ABI in both engines.
SWF 10 gains fixed nonenumerable scaleZ/rotationX/Y/Z; SWF 9 callers
do not see them. RotationZ aliases rotation in the old 2D route;
scaleZ and rotationX/Y promote the local affine on write. The live
matrix resource retains scalar-authoring state, signed scales, shear
and collapsed column directions. Rotation uses Rz*Ry*Rx in degrees.
Raw linear changes invalidate that state; translation-only changes do not.
No change to the numeric Matrix3D.decompose contract. Finite-only
coefficient validation, atomic affine/pose publication and GC are shared.

The [native regression](../tests/avm2_scene3d_translation.cpp) now tests
scale/angle defaults, promotion, negative and zero scales, angle normalization,
gimbal state, shear, homogeneous row, allocation rollback and GC.
The [new SWF trace](../tests/fixtures/avm2/swf10/SpatialBasisMovie.as),
[AS3 tutorial](../examples/actionscript/swf10_spatial_basis/README.md)
and [C89 tutorial](../examples/embedding/scene3d_clip/README.md) demonstrate
the same contract. Reproduce in the player-images profile:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_translation flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_translation$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialBasisMovie.as \
  flashVM/examples/actionscript/swf10_spatial_basis/SpatialBasisTutorial.as
```

Acceptance: [GitHub Actions 51873680510](https://github.com/bhgv/flashVM/actions/runs/51873680510)
on Linux x86-64 and ARM64, profile player-images. On each architecture:
35 focused tests passed (included in the broad suite); 419 passed, 16
skipped, zero failures out of 435 regressions. Fifty ASC-labelled compilations
and 51 interpreter/JIT run pairs (including both wrappers of the independent
displayobject_z numeric oracle). The spatial basis SWF had 18 native entries
and the tutorial three native entries, with both ASC optimization settings
on both architectures. Three C89 geometry/API/tutorial checks passed, including
signed-scale recovery after rotation. Relative source paths and line anchors
in 38 changed reference/tutorial pages passed. Native Windows and Android
executions were not exercised in this series.

Remaining: exact external Flash behavior for arbitrary signed scales, promotion
with defaults, shear, singular matrices and orientations near gimbal lock is
not established. Whole-Transform assignment, attached camera, perspective
rasterization, bounds, masks, input and Stage/Loader semantics remain open.
The original displayobject_z image setup is still not accepted.
R06 is open; this is numeric scalar support, not full Player 10/13 support.

## 0.2512 — R06 · Bidirectional DisplayObject translation

[DisplayObject.x/y/z](AVM2_DISPLAYOBJECT_Z.md) uses shared C89
[read](FVM_SCENE3D_CLIP_GET_TRANSLATION.md) and
[write](FVM_SCENE3D_CLIP_SET_TRANSLATION.md) operations. Reading absent Z
returns zero without promotion; writing Z, even zero, embeds the existing
affine pose. Spatial scalar writes preserve every other coefficient and
the live attachment identity. An affine-only X/Y keeps its original path.
The interpreter and JIT converge on the same publication barrier. Coercion
runs before selecting the current attachment; failed spatial writes preserve
the previous pose. SWF 9 excludes the new fixed z trait. Stage rejects a z write.

The [native regression](../tests/avm2_scene3d_translation.cpp) exercises
promotion, atomic allocation failures, GC, matrix identity and shared coordinate
readback. The [SWF fixture](../tests/fixtures/avm2/swf10/SpatialTranslationMovie.as),
[AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md) and
[C89 tutorial](../examples/embedding/scene3d_clip/README.md) demonstrate the
scalar and matrix paths. The SWF 9 gate checks dynamic visibility and reflection. Caller version is
also propagated through with-scope lookup; legacy button tests explicitly
select the SWF 9 profile.

The numeric method of external displayobject_z from pinned Ruffle revision
02ba23c03a2c777d05ccc74af0cd5d733a23aebd is checked by a
[separate runner](../tests/fixtures/avm2/swf10/run_displayobject_z_trace.py)
without its image and Stage.scaleMode setup. The original full movie returned
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) (-5) in both engines. The runner keeps the original numeric method
and the complete reference text; both document wrappers (Sprite and MovieClip)
passed the numeric comparison. The complete movie is not accepted; the Stage.scaleMode setup path requires
separate diagnosis.

Reproduce from repository root with the player-images profile used by the
[AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md):

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_translation flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_translation$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTranslationMovie.as
git -C ruffle-asc sparse-checkout add tests/tests/swfs/avm2/displayobject_z
python3 flashVM/tests/fixtures/avm2/swf10/run_displayobject_z_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_displayobject_z_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline --movieclip-wrapper
```

Acceptance: [GitHub Actions 51871686449](https://github.com/bhgv/flashVM/actions/runs/51871686449)
on Linux x86-64 and ARM64, profile player-images. On each: 35 selected tests
passed (included in the broad suite); 419 passed, 16 skipped, zero failures
out of 435 broad regressions. Forty-six independent ASC compilations (SWF 9
and 10, both optimization settings) produced 92 interpreter/JIT executions
per architecture: JIT runs used native entries with no interpreter fallback.
The translation movie had nine native entries in both ASC settings on both
architectures. Three C89 geometry/API/tutorial checks passed. Relative source
paths and line anchors in 30 changed reference/tutorial pages passed.
The native Windows and Android builds were not exercised in this series.

Remaining: Scale/rotation synchronization, camera attachment, whole-Transform
assignment, projected rasterization, bounds, masks, input and Stage/Loader
semantics. The finite-only spatial policy is intentionally explicit; unusual
nonfinite inputs and the external image comparisons are not established Flash
Player compatibility. R06 remains open.

## 0.2511 — R06 · Live Matrix3D attachments through a common C ABI

[Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) now returns the exact bound
object. A second owner is rejected (#2189); a detached object may be attached
again. Raw data and position reads, clone() and relative matrices remain copies.
The same [binding](FVM_SCENE3D_CLIP_BIND_MATRIX3D.md),
[lookup](FVM_SCENE3D_CLIP_GET_MATRIX3D.md) and
[mutation](FVM_SCENE3D_MATRIX3D_SET.md) C89 functions serve both AVM2 engines
and native hosts. Typed, dynamic and bound invokes share the mutation barrier.
Numeric set_pose and set_transform retain their independent-copy contracts.
Failed allocations preserve both managed edges, affine and matrix coefficients.
The full and background collectors trace both edges and retire unreachable cycles.

The [native regression](../tests/avm2_scene3d_attachment.cpp) sweeps allocation
boundaries, foreign contexts, numeric binding/clearing, redraw and both GC
paths with both string policies. The [SWF fixture](../tests/fixtures/avm2/swf10/MatrixAttachmentMovie.as),
[AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md) and
[C89 tutorial](../examples/embedding/scene3d_clip/README.md) demonstrate
live identity, mutation, cloning and detachment. Reproduction follows the 0.2509
ASC commands and the new reference pages.

[GitHub Actions 51863740599](https://github.com/bhgv/flashVM/actions/runs/51863740599)
confirmed the initial implementation on Linux x86-64 and ARM64: 418 of 434
passed, 16 skipped, zero failures, 34 focused C++ tests, three C89 checks and
80 ASC/SWF playbacks per architecture, including the pinned unmodified
[TransformBasics](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics)
source and recorded output. Both ASC optimization settings and both engines
matched that reference. A local executor was unavailable.

[Final acceptance 51865631206](https://github.com/bhgv/flashVM/actions/runs/51865631206)
repeated all counts on both architectures with the expanded compose/reentrant
callback fixture, new C89 live mutation tutorial and RU/EN documentation.
The C example printed live 80.000 20.000; both engine/optimization pairs
matched the complete SWF oracle. Relative paths and line anchors in 67
changed reference/tutorial pages passed. The source index generator identified
10 scoped pages for refresh; unrelated pages are kept unchanged.

Still open: reverse scalar-to-Matrix3D synchronization, attached camera,
Transform copying, projected rendering/viewport/hit tests and the full
geom_transform corpus. This completes the attachment slice, not R06 or the
SWF 10 profile.


## 0.2510 — R06 · Transform null transitions and Matrix3D text

In SWF 10, [Transform.matrix](AVM2_TRANSFORM_MATRIX.md) promotes the local
affine to Matrix3D when written with null; an already spatial pose is
unchanged. [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) written with
null resets the local affine to identity. Both operations reuse the C89
conversion and transactional setter. Passing two nulls to the separate
numeric API still preserves affine. SWF 9 behavior remains unchanged.

Default Matrix3D string conversion returns [object Matrix3D];
getRelativeMatrix3D(null) uses the precise TypeError #2007 text from the
[TransformBasics oracle](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics).
Transitions follow the
[recorded geom_transform trace](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/geom_transform/output.txt).
This is a partial correction, not acceptance of the external corpus: live
Matrix3D ownership, scalar synchronization, camera, Transform copying and
rendering remain open.

The [SWF 10 fixture](../tests/fixtures/avm2/swf10/SpatialTransformMovie.as),
[SWF 9 fixture](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as) and
[AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md)
exercise new transitions, text and the historical SWF 9 error.
Sources were prepared through GitHub after the local executor disconnected.
Reproduction: compile with ASC and run both engines using the 0.2509 commands.

[GitHub Actions 51861147601](https://github.com/bhgv/flashVM/actions/runs/51861147601)
confirmed 417 of 433 regressions passed, 16 skipped, zero failures on each
of Linux x86-64 and ARM64, plus the 33 C++ programs, three C89 checks and 72
ASC/SWF playbacks. All verified JIT runs entered native code. Relative links
and line anchors in 12 reference and tutorial pages were checked, and the
source-link generator did not require changes in those pages. Unrelated
historical pages were not reformatted. Local builds were unavailable for this
series because the executor disconnected; the evidence is from CI.


## 0.2509 — R06 · AS3 Transform spatial snapshots and atomic 2D/spatial transitions

SWF 10 [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) and
[Transform.getRelativeMatrix3D](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.md) now use the
common native clip storage and C89 API from both engines. The adapter checks the
calling ABC's container version, exposes the same typed, runtime-name and bound
method behavior, advertises nonenumerable fixed members and rejects the new
members for a SWF 9 caller.

[fvm_scene3d_clip_set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.md) copies all
16 binary32 entries and synchronizes the unprojected XY affine fallback in one
operation. Invalid input or an allocation failure preserves both matrices.
Affine assignment clears the spatial snapshot, and a null spatial assignment
clears it while keeping the current XY fallback. The numeric-only set_pose
retains its independent storage behavior. AS3 matrix returns null for an
explicit pose; matrix3D returns a fresh managed snapshot or null.

[fvm_scene3d_clip_relative_pose](FVM_SCENE3D_CLIP_RELATIVE_POSE.md) computes
inverse(target_world) * source_world for real native clips, including viewport
content origins. The C outputs are transactional. The AS3 binding returns
null when no source ancestor has an explicit pose. Both new C calls use the
existing native storage and checked math without duplicated JIT arithmetic.

[Native regression](../tests/avm2_scene3d_clip.cpp) checks mixed ancestry,
relative coordinates, singular and foreign targets, allocation failure at every
boundary for initial spatial assignment, replacement and return to 2D; clear
preserves the current affine. [SWF 10 fixture](../tests/fixtures/avm2/swf10/SpatialTransformMovie.as)
checks typed/late reads, writes, bound method, reflection and exceptions.
[SWF 9 fixture](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as)
checks member absence, reflection and reference errors. Both are compiled by
ASC without and with optimization and played in the interpreter and native
JIT. The [AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md)
and [C89 tutorial](../examples/embedding/scene3d_clip/README.md) include expected
traces, ownership and per-member API links in both languages.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_clip flashvm_tests_avm2_timeline flashvm_examples_embedding_scene3d_clip_main
ctest --test-dir build-r06 -R '^(flashvm_tests_avm2_scene3d_clip|flashvm_examples_embedding_scene3d_clip_main)$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r06/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTransformMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r06/flashvm_tests_avm2_timeline --swf-version 9 flashVM/tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as
```

The pinned ASC checkout steps are in the tutorial. The unprojected XY fallback
is not perspective rendering. Coherent scalar mutation, whole Transform copy,
attached cameras, exact Player null and relative scrollRect/Stage semantics,
projected pixels/bounds/masks/input, mixed Loader versions and serialization
remain open. R06 is not complete.

Local x86-64: 33 C++ regression programs, 56 compiler-generated SWF 10
playbacks (including the pinned Vector fixtures), four SWF 9 playbacks and
12 playbacks of the three AS3 tutorials in both engines and optimization
settings. Total 72 ASC/SWF playbacks. The new SWF 10 fixture, SWF 9 fixture and
spatial-tree tutorial have respectively 7, 6 and 3 native entries per JIT
run, with no interpreter fallback. Strict C90/C++98 compilation passed; the
C89 tutorial printed relative 5.000 7.000 0.000, fallback 50.000 20.000,
reset 10.000 20.000. Both new C ABI symbols were verified with nm.

The new native operations and C++ regression also passed ASan/UBSan when
linked to the remaining uninstrumented headless library (leak detection off).

**Open compatibility check.** The independent
[Shumway/Ruffle TransformBasics oracle](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics) was compiled with ASC
optimization on and off and played in both engines. All four reference trace
comparisons differed. The staged snapshots currently accept assignment of one
Matrix3D to two clips; Player rejects the second attachment with ArgumentError
#2189. Matrix3D string conversion is [object Object] instead of [object Matrix3D];
the null-target TypeError message differs (code #2007 is covered by our test).
After the accepted second assignment, the second object has a pose instead of
the oracle's null after rejection. This oracle is not acceptance evidence;
a single-owner managed Matrix3D attachment, mutation synchronization and
accurate string representation remain necessary. These four comparisons were
additional to the 72 successful playbacks.

[GitHub Actions 51858675041](https://github.com/bhgv/flashVM/actions/runs/51858675041)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **417 passed, 16 skipped and zero failed
out of 433** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.
Additionally all 72 positive ASC/SWF trace playbacks and three checks of
the C89 API and tutorials passed on each architecture. The four external
TransformBasics comparisons described above remain separate, failing local checks.

## 0.2508 — R06 · Native clip pose snapshots and spatial ancestry

Three new [C89 operations](SCENE3D_CLIP.md) connect the spatial numeric layer
to real native MovieClip nodes: [`fvm_scene3d_clip_set_pose`](../include/flashvm/scene3d.h#L126),
[`fvm_scene3d_clip_get_pose`](../include/flashvm/scene3d.h#L134), and [`fvm_scene3d_clip_world_pose`](../include/flashvm/scene3d.h#L148).
The [shared implementation](../src/capi/scene3d_clip.cpp) stores an independent
managed Matrix3D snapshot in the traced private clip state. Publication is
transactional; clearing the edge returns future numeric queries to the
current affine pose. No user-data pointer or mutable script matrix is retained.

World composition follows physical parent edges, embeds ordinary affine nodes,
applies scrollRect's content offset before spatial projection, reports whether
any explicit pose was found, and rejects invalid, cyclic or overlong graphs.
The binary32 matrix and flag are written together only on success. Legacy
affine rendering is deliberately unchanged. Normal affine reads retain their
existing conversion/callback semantics.

The new [live graph regression](../tests/avm2_scene3d_clip.cpp) exercises
real native parent and child creation, snapshot ownership, mixed hierarchy,
viewport offsets in Z, inverse picking, traced string GC, allocator-failure
rollback for initial insertion and replacement, foreign contexts, malformed
and cyclic ancestry, clearing and detach. Strict C++98 checks with warnings
as errors passed. The [C89 tutorial](../examples/embedding/scene3d_clip/README.md)
and [Russian tutorial](../examples/embedding/scene3d_clip/README.ru.md) print
pose 1 stage 70.000 43.500 followed by pose 0 stage 40.000 37.000. All
three public functions have separate Russian/English reference pages, connected
to the source, tutorial, API index and example catalog.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_clip flashvm_tests_scene3d_api flashvm_examples_embedding_scene3d_clip_main flashvm_examples_embedding_scene3d_pick_main
ctest --test-dir build-r06 -R '^(flashvm_tests_(avm2_scene3d_clip|scene3d_api)|flashvm_examples_embedding_scene3d_(clip|pick)_main)$' -V
```

Local x86-64 headless: 33 C++ tests, the C90 numeric ABI test, both C89
tutorials and 60 compiler-generated SWF playbacks passed. All three new
symbols have unmangled C linkage. The new native geometry query has no
separate interpreter/JIT implementation; future AS3 dispatch should call
the same API. The existing AVM2 native JIT cases were rerun, not replaced by
a numeric-only test.

Still open: coherent DisplayObject scalar transforms and Transform.matrix3D,
attached perspective, AS3 version gates, projected pixels, bounds and input
hit testing. Spatial poses currently affect only the new numeric query,
not rendering or the old Transform.matrix. Pose transport and Stage coverage
remain unaccepted. R06 is not complete.

[GitHub Actions 51856154725](https://github.com/bhgv/flashVM/actions/runs/51856154725)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **417 passed, 16 skipped, zero failed out of 433**
in the selected regressions. The existing AVM2 fixtures confirmed native JIT.
The separate C ABI test and both C89 tutorials also passed on both architectures.

The documentation-only revision adds a [geometry method reference](AVM2_SWF10_GEOMETRY_REFERENCE.md)
with 41 constructor/method contracts, each in English and Russian (82 pages).
It includes signature, parameters, result, mutation, errors, ownership,
threading, limits, source references and an executable fragment with expected trace.
The tutorial README now links the demonstrated APIs individually. All 41
fragments were assembled into a document class and compiled by ASC with
optimization on and off. Four local x86-64 playbacks (both engines and both
optimization settings) matched all traces; each JIT run had 44 native entries
and zero fallback. Markdown was expanded after CI, with no runtime or test
source changes.

## 0.2507 — R06 · Shared spatial scene math and C89 interface

The numeric foundation of R06 is now implemented in
[scene3d_math.cpp](../src/avm2/scene3d_math.cpp), using the existing
Matrix3DData and Vector3DData layer.
It embeds affine transforms in spatial homogeneous matrices, composes
parent and child transforms, computes source relative to a target,
projects around a supplied camera center, and finds local x/y on a
tilted plane from a stage pixel. The inverse plane computation also
works for a collapsed local Z axis, but rejects an eye-plane
intersection or collapsed projected area. Invalid or nonfinite inputs
do not publish invalid positions.

The [C89 embedding interface](../include/flashvm/scene3d.h) exposes
[fvm_scene3d_from_affine](../include/flashvm/scene3d.h#L70), [fvm_scene3d_compose](../include/flashvm/scene3d.h#L77), [fvm_scene3d_relative](../include/flashvm/scene3d.h#L87),
[fvm_scene3d_project](../include/flashvm/scene3d.h#L99) and [fvm_scene3d_unproject](../include/flashvm/scene3d.h#L111). Its
[implementation](../src/capi/scene3d.cpp) uses the same math, with
transactional pointer and coefficient checks. All data belongs to
the caller; no VM context, allocation, callbacks or graphics device.
Matrices use binary32 coefficients and the camera uses double coordinates.
This adds a reusable C ABI for future scene integration, without
changing the existing 2D transform path.

See the [API guide](SCENE3D_MATH.md) /
[RU](SCENE3D_MATH.ru.md) and the [plane picking tutorial](../examples/embedding/scene3d_pick/README.md) /
[RU](../examples/embedding/scene3d_pick/README.ru.md), including line-by-line
bilingual comments, ownership, error handling and an expected output.
Geometry, projection and AMF3 headers also receive additional Russian
descriptions of members and retained state.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_math flashvm_tests_scene3d_api flashvm_examples_embedding_scene3d_pick_main
ctest --test-dir build-r06 -R '^(flashvm_tests_(avm2_scene3d_math|scene3d_api)|flashvm_examples_embedding_scene3d_pick_main)$' -V
```

[Numeric regression](../tests/avm2_scene3d_math.cpp) covers 357 tilted points,
mixed hierarchies, sibling-relative coordinates, homogeneous matrices,
singular and eye-plane cases. A [C test](../tests/scene3d_api.c)
exercises the exported C linkage, hierarchy, projection, inverse plane,
alias validity and transactional errors. Local isolated C90/C++98
strict builds, ASan/UBSan with leak detection disabled, and linkage against
the full x86-64 headless runtime passed. The runnable tutorial prints
stage 58.333 38.889 and local 25.000 10.000.

This is a numerical foundation, not complete R06 acceptance. Actual
DisplayObject z/scaleZ/rotationX/rotationY, Transform.matrix3D and
perspective attachment, projected display bounds, shared render and
input coordinates, masks, and device integration remain to be implemented
and tested; no Stage3D support is claimed.

The complete local selected run passed 32 C++ executables, the C ABI
regression, the C tutorial and 60 compiler-generated SWF playbacks.
The new C ABI symbols were verified with nm as unmangled exports.

[GitHub Actions 51854127471](https://github.com/bhgv/flashVM/actions/runs/51854127471)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **416 passed, 16 skipped and zero failed
out of 432** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed the existing AVM2 native JIT regressions.
The C89 spatial API and runnable tutorial also passed in both jobs
(two additional tests outside the 432-test set). Five individual API reference
pages are available in each language, linked from the guide and tutorial. Their
C89 syntax snippets and relative links were checked after the CI run.

## 0.2506 — R04 and R05 · Dictionary AMF3 and matrix orientation

[Dictionary AMF3](../src/avm2/amf3_dictionary.hpp) adds marker 0x11
to ByteArray object encoding 3 in SWF 10 and later. The
[reader](../src/avm2/amf3_read_dictionary.inc) and
[writer](../src/avm2/amf3_write_dictionary.inc) retain the weak-key flag,
string and serializable object keys, cyclic references and aliases.
The writer snapshots live pairs under roots and tracks object identity
independently of movable GC slot numbers. Integer keys serialize as
decimal strings; collisions between an integer and the same string
are refused with #2004 without changing the existing ByteArray,
position or source Dictionary. Other primitive wire keys, nested
unsupported classes, AMF0 Dictionary and unversioned SOL/transport
remain outside this implementation.

[Matrix3D components](../src/avm2/matrix3d_components.cpp) and their
[typed AVM2 bridge](../src/avm2/matrix3d_component_values.cpp) add
decompose and recompose with Orientation3D.EULER_ANGLES,
AXIS_ANGLE and QUATERNION. The three Vector3D snapshots are independent
of their source matrix. Signed fractional translations, nonuniform
scale, odd reflections on Z, gimbal lock, collapsed axes and recovery
are covered. Affine decomposition strips shear and perspective,
and uses a deterministic basis for zero scales. The numeric behavior
is documented for the implemented cases, including
[reference compose traces](https://github.com/ruffle-rs/ruffle/blob/358beabf5a49807bafd0122a73ff62514ceb4b9a/tests/tests/swfs/avm2/matrix3d_compose/output.txt)
and [edge cases](https://github.com/ruffle-rs/ruffle/blob/7d0d83720234d77654ed56eaabf0bcc7230bd1a5/tests/tests/swfs/avm2/matrix3d_recompose_edge_cases/output.txt).
Orientation3D participates in the existing SWF 10 admission gate.

[Matrix interpolation](../src/avm2/matrix3d_interpolate.cpp) adds
static interpolate and instance interpolateTo: linear translation,
normalized shortest-arc quaternion interpolation, alias-safe updates
and rejection of an invalid rotation. Raw scaled bases contribute to
rotation extraction, but scale and shear are not interpolated by this
implementation. The [later-version reference](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/matrix3d_interpolate/output.txt)
informed the numeric sample; it does not establish Player 10 parity
for all inputs.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_dictionary_amf flashvm_tests_avm2_matrix3d_components flashvm_tests_avm2_matrix3d_interpolate flashvm_tests_avm2_vector_nested flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(dictionary_amf|matrix3d_components|matrix3d_interpolate)' -V
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as flashVM/examples/actionscript/swf10_*/*.as
```

[AMF tests](../tests/avm2_dictionary_amf.cpp) cover distinct wire bytes,
keys, truncation, limits, weak/strong GC, version boundaries and faults.
[Component tests](../tests/avm2_matrix3d_components.cpp) compare 27 traces,
eight errors and numeric round trips. [Interpolation tests](../tests/avm2_matrix3d_interpolate.cpp)
compare five traces, six errors and rotations including short arcs.
These run in both engines with native entries where supported.
[ComponentsMovie](../tests/fixtures/avm2/swf10/ComponentsMovie.as),
[DictionaryMovie](../tests/fixtures/avm2/swf10/DictionaryMovie.as)
and [InterpolationMovie](../tests/fixtures/avm2/swf10/InterpolationMovie.as)
compile real SWF 10 ABC via ASC in both optimization settings.

Local x86-64 headless tests passed 31 executables and 60 ASC playbacks
(13 fixtures plus two tutorials, two optimization settings, two engines). Strict C++98
checks of the new component, interpolation and codec sources passed.
The isolated Dictionary changes also passed ASan/UBSan with leak
detection disabled.

### Nested typed containers

[Vector type binding](../src/avm2/vector_types.cpp) resolves two levels of
`Vector.<Vector.<T>>` for int, uint, Number, *, Object and flash.geom.Vector3D.
Two passes handle forward TypeName references. Static and runtime types share
class identity and qualified names. Rows default to null. The outer Vector
checks the exact inner specialization and retains references across collection.
An incompatible row raises #1034 without replacing the old value.
Static uses and dynamic applications of a third level return
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48). AMF3 writing of nested specializations fails before
publishing bytes because nested class aliases are not implemented.
A graph containing ordinary one-level vectors inside `Vector.<*>` still works.

[The SWF test](../tests/avm2_vector_nested.cpp) checks 17 traces and three
errors per engine, SWF 9 rejection, duplicate type identities, a cycle with
a shared row, enumeration and unsupported depth/serialization.
[The ASC movie](../tests/fixtures/avm2/swf10/NestedVectorMovie.as) exercises
all six base types and checks 12 trace lines with both optimization settings.
On Linux x86-64 both engines passed, including five native entries for each
compiled variant. ASan and UBSan passed for avm2_vector_nested, avm2_vector,
avm2_vector_amf and avm2_vector_collections with leak detection disabled.

### API guides and runnable tutorials

New bilingual guides cover [geometry](AVM2_SWF10_GEOMETRY.md) /
[RU](AVM2_SWF10_GEOMETRY.ru.md) and [typed containers / AMF3](AVM2_SWF10_CONTAINERS.md) /
[RU](AVM2_SWF10_CONTAINERS.ru.md). The runnable, line-commented
[spatial projection tutorial](../examples/actionscript/swf10_geometry/README.md) /
[RU](../examples/actionscript/swf10_geometry/README.ru.md) and
[shared typed graph tutorial](../examples/actionscript/swf10_typed_data/README.md) /
[RU](../examples/actionscript/swf10_typed_data/README.ru.md) include expected traces,
build instructions, API links, ownership, usage and restrictions.
The ASC harness executes both tutorials in both engines and optimization settings.

R04 and R05 remain partial. Arbitrary Vector specializations beyond two levels and
full generic semantics, unsupported Dictionary keys and AMF paths,
Matrix3D.pointAt and Utils3D.pointTowards, exhaustive nonfinite and
singular sign parity and the R06 display-tree integration remain open.

[GitHub Actions 51853363389](https://github.com/bhgv/flashVM/actions/runs/51853363389)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **415 passed, 16 skipped and zero failed
out of 431** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2505 — R05 · Matrix3D, perspective and homogeneous projection

[Matrix3D](../src/avm2/matrix3d.cpp) now has binary32 column-major
coefficients, independent rawData and position objects, determinant,
clone, identity, transpose and inversion. Singular inversion leaves
the matrix unchanged. Append and prepend support full matrix
composition, translation, scale and rotation with an optional pivot.
transformVector, deltaTransformVector and transformVectors use the
same numeric implementation from both execution engines. The
[math layer](../src/avm2/matrix3d_math.cpp) preserves fractional
coordinates and the homogeneous row for general 4x4 products.

The standalone [PerspectiveProjection](../src/avm2/perspective.cpp)
starts with a horizontal field of view of 55 degrees on a 500-pixel
surface, a copied Point center and mutually converted focal length
and angle. Invalid limits produce #2182 or #2186, null center produces
#2007. toMatrix3D returns a fresh matrix with depth in the homogeneous
coordinate. The center is reserved for applying the camera to the
display tree in R06.

[Utils3D](../src/avm2/utils3d.cpp) implements projectVector and
projectVectors for typed numeric buffers. It preserves the input UV
coordinates, writes the reciprocal homogeneous depth in T and
grows short nonfixed destinations. Nulls, type errors and fixed
short buffers are checked.

Reproduce with the SWF 10 profile and pinned ASC checkout of 0.2504.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_matrix3d flashvm_tests_avm2_utils3d flashvm_tests_avm2_projection flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(matrix3d|utils3d|projection)$' -V
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as
```

[Matrix tests](../tests/avm2_matrix3d.cpp) check 32 traces and eight
errors, including singular matrices and rotations around nonzero pivots.
[Projection tests](../tests/avm2_projection.cpp) compare four focal
lengths with the [independent reference output](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/perspective_projection/output.txt),
four traces and six errors. [Utils3D tests](../tests/avm2_utils3d.cpp)
check seven traces and five errors, including the recorded
[projection values](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/utils3d/output.txt).
All three check SWF 10 admission and native entries when JIT is available.
The original [Matrix3DMovie](../tests/fixtures/avm2/swf10/Matrix3DMovie.as),
[ProjectionMovie](../tests/fixtures/avm2/swf10/ProjectionMovie.as) and
[Utils3DMovie](../tests/fixtures/avm2/swf10/Utils3DMovie.as) also
exercise real ASC-generated ABC in both modes.

R05 remains partial: decomposition, recomposition, orientation,
interpolation and aiming are still open in this version. R06 scene
integration and inverse hit testing, GPU rendering, remaining APIs
and exhaustive nonfinite behavior have not been accepted.

Local Linux x86-64 headless verification passed 26 executables and
36 ASC playbacks (nine cases, two optimization settings, two engines).
The new sources passed strict C++98 syntax checks with warnings as errors.

[GitHub Actions 51852015373](https://github.com/bhgv/flashVM/actions/runs/51852015373)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **411 passed, 16 skipped and zero failed
out of 427** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2504 — R04 and R05 · ASC, weak Dictionary values and Vector3D

The independent [ASC tests](../tests/fixtures/avm2/swf10/run_asc_trace.py)
exposed a runtime lookup failure (#1065) when the compiler emits a
Multiname containing the public, AS3 and __AS3__.vec namespaces.
[Factory lookup](../src/avm2/builtin_names.cpp) now recognizes the package
in a set before applytype. Static TypeName binding still checks a qualified
base. Deleting a numeric Vector property reports success while keeping the
dense element. Reference searches accept an Object probe.

A weak [Dictionary](../src/avm2/library_dictionary.cpp) previously kept
its value alive even after the key expired. After final marking, the
[owner sweep](../src/gc/common/weak_object.cpp) drops the private pair's
value edge. An otherwise unreachable value can be reclaimed on the next
collection. A strong path from the value back to the key still keeps it
alive. [The test](../tests/avm2_dictionary_gc.cpp) covers both engines,
both collectors, both string policies, finalizer revival, reuse and teardown.
The isolated GC change reproduced the old failure and passed ASan/UBSan
on Linux x86-64 with leak detection disabled.

[Vector3D](../src/avm2/vector3d.cpp) exposes x/y/z/w, length, lengthSquared,
three shared axes, clone, toString and spatial operations including dot and
cross products, normalization, projection, angle and distance. Its
[math](../src/avm2/vector3d_math.cpp) preserves fractional coordinates.
The asymmetric fourth-coordinate nearEquals test follows
[recorded Player output](https://github.com/ruffle-rs/ruffle/blob/4e689c6c17dbf62273f611a5fa8bb7d3c00650a3/tests/tests/swfs/avm2/vector3d/output.txt#L212-L224).
The [SWF fixture](../tests/avm2_vector3d.cpp) compares 43 traces and
seven errors per engine, checks GC and rejects SWF 9. `Vector.<Vector3D>`
adds nullable typed elements, exact class identity and checked assignments.
AMF3 for that additional specialization, other classes, full namespace
precedence and later Player APIs remain open. R04 and R05 are partial.

Reproduce with the player-images profile below, Java and Python 3.
Only compile-time imports use the pinned Ruffle sources. The VM loads
the generated test SWFs, never the import library. Original documents
[VectorMovie](../tests/fixtures/avm2/swf10/VectorMovie.as) and
[Vector3DMovie](../tests/fixtures/avm2/swf10/Vector3DMovie.as) run alongside
four external reference cases. No external binaries are vendored.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector3d flashvm_tests_avm2_dictionary_gc flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(vector3d|dictionary_gc)$' -V
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals tests/tests/swfs/avm2/{vector_enumeration,vector_int_access,vector_int_delete,array_vector_null_callback}
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as
```

Local Linux x86-64 headless verification passed 23 executables and
24 ASC playbacks (six cases, two optimization settings, interpreter
and native JIT). This checks compiler-generated ABC against expected
traces, without claiming an Adobe playerglobal or hardware GPU check.

[GitHub Actions 51850940541](https://github.com/bhgv/flashVM/actions/runs/51850940541)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **408 passed, 16 skipped and zero failed
out of 424** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2503 — R04 · Vector callbacks, splice and sort

[Callbacks](../src/avm2/vector_callbacks.cpp) implement map, filter, some,
every and forEach. They snapshot the initial length, read each element
live and root the current item, index, receiver, callback result and
unpublished output. Predicate methods use strict Boolean results.
A direct SWF 10 AS3::map call executes the callback and yields undefined.
The public map returns a new Vector with the input specialization.

[Splice](../src/avm2/vector_splice.cpp) returns a variable-length Vector
of the removed items. It supports negative offsets and delete counts.
The historical SWF 10 behavior allows splice to resize a fixed Vector,
preserving its fixed flag. Coercion can run user code after the tail moves,
so the destination is checked again for each insertion.
[Sort](../src/avm2/core_calls.inc) reuses the [Array ordering code](../src/avm2/array_sort.cpp)
for numeric, text, descending, unique, index and comparator modes. Direct
AS3::sort returns the receiver. Both engines use the existing shared
AVM2 handlers. The SWF admission ceiling is unchanged.

Behavior references include [VectorImpl.as](https://github.com/adobe/avmplus/blob/master/core/VectorImpl.as),
[VectorClass-impl.h](https://github.com/adobe/avmplus/blob/master/core/VectorClass-impl.h)
and [AVMPlus version switches](https://github.com/adobe/avmplus/blob/master/core/AvmCore.cpp#L5950-L5973).
The [callback](../tests/avm2_vector_callbacks.cpp), [splice](../tests/avm2_vector_splice.cpp)
and [sorting](../tests/avm2_vector_sort.cpp) tests use original SWF 10 bytecode.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector_callbacks flashvm_tests_avm2_vector_splice flashvm_tests_avm2_vector_sort
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector_(callbacks|splice|sort)$' -V
```

Local Linux x86-64 runs passed in the interpreter and native JIT,
including 13 callback movies, 16 splice traces, four splice faults,
GC, mutation during conversion, throw propagation and work limits.
Separate coverage is still needed for extracted AS3 namespace closures,
mixed namespace sets, independent compiler output, exact sort tie order
and further Vector element types. R04 remains open.

[GitHub Actions 51850135057](https://github.com/bhgv/flashVM/actions/runs/51850135057)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **406 passed, 16 skipped and zero failed
out of 422** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2502 — R04 · Vector conversions, methods, enumeration and AMF3

[Class conversion](../src/avm2/vector_conversion.cpp) preserves identity
and fixed length for the same specialization. For a different Vector,
Array or indexed object it reads length once, then fetches and coerces
each element into a rooted, variable-length result. The four call forms
share the [AVM2 C ABI](../src/avm2/handlers.cpp) in both execution modes.
[Live enumeration](../src/avm2/enumeration.cpp) uses one-based cursors,
numeric zero-based keys and current values. Shrinking terminates stale cursors.

[Front edits](../src/avm2/vector_value.cpp) add shift and unshift.
[Sequence methods](../src/avm2/vector_methods.cpp) add reverse, slice,
concat, indexOf, lastIndexOf, join, toString and toLocaleString.
SWF 10 concat appends argument blocks in reverse order. The
[AVMPlus implementation](https://github.com/adobe/avmplus/blob/master/core/VectorImpl.as)
documents these legacy semantics. Join bounds recursion and preserves NUL bytes.

ByteArray AMF3 [reading](../src/avm2/amf3_read_vector.inc) and
[writing](../src/avm2/amf3_write_vector.inc) cover markers 0x0d–0x10,
big-endian numbers, fixed length, object and string references and cycles.
The object marker distinguishes wildcard (*) from unnamed Object.
A known SWF 10 or later script is required. Other class aliases, AMF0,
unversioned SOL and transports remain outside this support.

Use the player-images profile below and run the [collection](../tests/avm2_vector_collections.cpp),
[method](../tests/avm2_vector_methods.cpp) and [wire](../tests/avm2_vector_amf.cpp) fixtures.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector flashvm_tests_avm2_vector_collections flashvm_tests_avm2_vector_methods flashvm_tests_avm2_vector_amf
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector(_collections|_methods|_amf)?$' -V
```

Local Linux x86-64 headless tests passed in the interpreter and native
JIT without fallback. Collection and method fixtures compare 19 and 28
traces, five and three errors per mode, and a work limit. The AMF3 fixture
checks independent bytes, GC, truncation, bounds and the SWF 9 rejection.
R04 remains open for callback methods, splice, sort, other element classes,
nested specializations, compiler coverage and independent SWFs.

[GitHub Actions 51849342842](https://github.com/bhgv/flashVM/actions/runs/51849342842)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **403 passed, 16 skipped and zero failed
out of 419** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2501 — R04: five Vector specializations and applytype

[Vector type binding](../src/avm2/vector_types.cpp) resolves the built-in
`__AS3__.vec::Vector` factory and statically named `Vector.<int>`,
`Vector.<uint>`, `Vector.<Number>`, `Vector.<*>` and `Vector.<Object>`.
ABC applytype (0x53) uses the same [C ABI call handler](../src/avm2/handlers.cpp)
from the interpreter and native JIT. Each specialization has its own class
token and exact reference type; `Vector.<*>` and `Vector.<Object>` are distinct.
Unimplemented element class parameters are not silently equated to Object.
The linker and builtin class materialization gate the new feature to SWF 10.

[Dense storage](../src/avm2/vector_value.cpp) supports construction with
length/fixed, canonical unsigned index reads and writes (including an append
at length), length/fixed accessors, push and pop. Numeric elements initialize
to zero; reference elements initialize to null. Assignment uses the existing
AS3 coercion, and push stages rooted converted values before resizing.
The shared [GC edge visitor](../src/gc/common/edges.cpp) traces managed
elements and strings. Capacity growth and copying charge the existing
configured memory limit and execution work scope. The native implementation
is original; [AVMPlus Vector semantics](https://github.com/adobe/avmplus/blob/master/core/VectorClass-impl.h)
were consulted for default values, fixed length and empty pop behavior.

[The executable fixture](../tests/avm2_vector.cpp) exercises five type
identities, 20 trace values, typed global slots, seven runtime error paths,
version/stack admission and collection with live object/string elements.
Build and run using the player-images profile below:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector$' -V
```

Validation: local C++98 syntax checks, including -Wall/-Wextra on the new
units, passed. A standalone ASan/UBSan check of fixture ABC structure and
static type mapping also passed (leak detection unavailable locally).
[Native CI run 51847526053](https://github.com/bhgv/flashVM/actions/runs/51847526053)
passed the three specialized Vector, TypeName and domain-memory tests
and the selected SWF/AVM2/codecs/worker/channel/mutex regressions on
Linux x86-64 and ARM64: **400 passed, 16 skipped, zero failed out of 416**
per architecture. The specialized fixture confirmed native JIT and zero
fallbacks. The verification branch contains identical runtime/test files.
This is a subset: class application to other authored/native reference types,
nested runtime specializations, casting from other containers, other Vector
methods, enumeration, AMF3 Vector serialization and compiler lowering remain
open. R04 is not complete.

## 0.2500 — R04: bounded ABC TypeName parsing

The ABC 46.16 reader now retains the base and single argument of a TypeName
instead of skipping its operands. It checks arity, nonzero base and both pool
indices, and accepts argument zero for the wildcard type. [Name graph validation](../src/avm2/generic_names.cpp)
accepts forward references, rejects a parameterized base and detects cycles
in the argument graph in linear time without recursion. The transient mark
array is bounded by the ABC allocation allowance. The movie linker admits
these records from SWF 10; SWF 9 returns UNSUPPORTED. TypeName parsing is a
prerequisite, not a claim that runtime Vector types are available. Runtime
class binding, applytype, typed Vector operations and AMF3 remain open.

[The fixture](../tests/avm2_generic_names.cpp) checks five retained links,
eight malformed records, 6000-node forward and cyclic chains, budget handling,
SWF 9/10 admission, and actual execution of an initializer with an unused
TypeName pool in both interpreter and native JIT. Reproduce in the profile
below with `cmake --build build-r04 --target flashvm_tests_avm2_generic_names`
and `ctest --test-dir build-r04 -R '^flashvm_tests_avm2_generic_names$' -V`.

Validation: local C++98 syntax checks and an additional ASan/UBSan
100,000-node graph check passed (leak detection unavailable locally).
[Native CI run 51845733709](https://github.com/bhgv/flashVM/actions/runs/51845733709)
passed both specialized TypeName/domain-memory tests and the selected
SWF/AVM2/codecs/worker/channel/mutex regressions on Linux x86-64 and ARM64:
**399 passed, 16 skipped, zero failed out of 415** per architecture.
The verification branch has identical runtime and test source blobs.
[Bundled dependencies 51846424941](https://github.com/bhgv/flashVM/actions/runs/51846424941)
also passed Linux/Windows/macOS builds and startup and Android ARM64 compilation;
this is not runtime TypeName or Vector acceptance on those platforms.

## 0.2499 — R04: checked AVM2 domain memory

SWF 10 admits the ten ABC domain-memory instructions `li8/li16/li32/lf32/lf64`
and `si8/si16/si32/sf32/sf64`, with verified operands and the existing shared
interpreter/JIT C entry-point dispatch. [Activation memory operations](../src/avm2/domain_memory_ops.cpp)
coerce operands before resolving the current buffer, then check the full range
before touching it. Integer loads of 8/16 bits are unsigned; 32-bit loads are
signed. Floating access uses IEEE binary32/binary64. All instructions are
little-endian regardless of ByteArray.endian and never move its cursor.

[Domain binding](../src/avm2/domain_memory.cpp) provides ApplicationDomain.domainMemory
and MIN_DOMAIN_MEMORY_LENGTH (1024) for SWF 10. Until assignment, a domain uses
zero-filled private scratch memory; null unbinds the selected ByteArray.
The domain strongly roots the selected buffer; the reverse subscriptions
are weak. Length changes and zlib replacements are checked before publication.
A shared ApplicationDomain shares its buffer within its owner context.
Cross-context worker ByteArray sharing and atomic memory operations remain open.

[Domain-memory test](../tests/avm2_domain_memory.cpp) covers FWS/CWS, all ten
instructions, range/type failures, signedness and IEEE special values,
independent and explicitly shared domains, GC and weak subscriptions.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_domain_memory
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_domain_memory$' -V
```

[Native CI run 51843738081](https://github.com/bhgv/flashVM/actions/runs/51843738081)
verified Linux x86-64 and ARM64 before publication: 23 exact trace values,
FWS/CWS, 20 admission failures, 7 runtime faults per mode and domain isolation,
with native JIT and zero fallback. The selected SWF/AVM2/codecs/worker/channel/
mutex regressions on each architecture: **398 passed, 16 skipped, zero failed
out of 414**. After building matching test executables, reproduce them with:

```sh
ctest --test-dir build-r04 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_|.*worker.*|.*channel.*|.*mutex.*)' --output-on-failure
```

The temporary CI-only branch used the same runtime and test source blobs as
master `85cceeee`. The [bundled-dependencies run 51844531928](https://github.com/bhgv/flashVM/actions/runs/51844531928)
also passed Linux, Windows and macOS builds/startup and Android ARM64 compilation.
Windows, macOS and Android runtime tests of the new feature are not established. R04 remains open for Vector, generic types, Dictionary
and remaining AMF3 behavior. No full SWF 10 or later compatibility claim.

## 0.2498 — R01: worker cancellation portability

The preceding Bundled dependencies Windows build failed on the GCC-specific
`__ATOMIC_ACQUIRE` / `__ATOMIC_RELEASE` calls in the C worker implementation.
The new [platform flag](../ports/stop_flag.h) preserves acquire/release
semantics on GCC/Clang, uses [MSVC interlocked intrinsics](https://learn.microsoft.com/en-us/cpp/intrinsics/interlockedcompareexchange-intrinsic-functions)
on Microsoft targets, and does not acquire a second mutex when cancellation
is read under the channel mutex. The [private worker record](../src/capi/worker_state.h)
is separated from its [lifecycle implementation](../src/capi/worker_c.c).
No public ABI change; the interpreter and JIT share the existing cooperative
polling/cancellation mechanism.

[Worker channel test](../tests/worker_stop_channel.c): 16 repetitions of
send and recv in a waiting worker and before start (64 native threads).
Checks idempotent stop, actual cancellation exception, unchanged pending
queue size and cleanup of wait registrations. No channel close is used
to unblock the worker. The [worker cancellation reference](WORKER_CANCELLATION.md)
distinguishes the script wrapper from direct raw C blocking I/O.

```sh
cmake --build build-r03 --target flashvm_tests_worker_stop_channel
ctest --test-dir build-r03 -R '^flashvm_tests_worker_stop_channel$' -V
```

Linux x86-64 Release player-images, without StyxRPC: **397 passed,
16 skipped, zero failed out of 413** SWF/AVM2/codecs/worker/channel/mutex
tests, including the previous native JIT sign-extension test.
Bundled dependencies [51840668567](https://github.com/bhgv/flashVM/actions/runs/51840668567) subsequently passed Linux, Windows and macOS builds/startup and Android ARM64 compilation. This is build/startup evidence, not execution of worker tests on all four targets.

## 0.2497 — R03/R04: rendering hints and AVM2 sign extension

SWF 10 FileAttributes now retains UseDirectBlit (0x40) and UseGPU (0x20)
as hints, per the [SWF v10 specification, p. 60](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=60).
The [document reader](../src/swf/document.hpp) still rejects reserved bits and
rejects these hints in older containers. The [C metadata query](../src/swf/movieclip_timeline.cpp)
returns the same flags for a rooted or detached clip after GC. No GPU backend
is selected or implied; the current software path remains available.

AVM2 recognizes the Player 10 sign-extension instructions `sxi1` (0x50),
`sxi8` (0x51), and `sxi16` (0x52), as described by the
[ActionScript memory reference](https://airsdk.dev/reference/actionscript/3.0/avm2/intrinsics/memory/package-detail.html).
The [decoder](../src/avm2/instruction_decode.cpp) uses the declaring plan's
SWF version for admission; the verifier records a single input and signed
integer output. For now admission is restricted to the SWF 10+ profile;
exact player/catalogue version distinctions are not yet established.
The [scalar operation](../src/avm2/scalar.cpp) masks the low bits and
computes the signed value using defined unsigned arithmetic. Primitive and
authored-object coercion use the existing numeric path. Both execution
engines dispatch through the same C ABI [`fvm_abc_numeric`](../src/avm2/handlers.cpp#L99) in
[handlers.cpp](../src/avm2/handlers.cpp); JIT does not require separate
instruction implementations per processor.

The [fixture](../tests/avm2_swf10_scalar_hints.cpp) verifies 17 cases
including boundaries, discarded high bits and primitive conversion,
all four combinations of render hints, FWS and CWS, both modes and
root/detached execution after GC. 544 trace comparisons across 32 initializer
executions; native JIT runs must have no interpreter entry or fallback.
Nine invalid fixtures check old versions, reserved bits and underflow
with inspection and transactional root/detached imports.

Reproduce with the player-images build (same configuration as below):

```sh
cmake --build build-r03 --target flashvm_tests_avm2_swf10_scalar_hints
ctest --test-dir build-r03 -R '^flashvm_tests_avm2_swf10_scalar_hints$' -V
```

Linux x86-64 Release, player-images, no StyxRPC: **354 passed, 16 skipped,
zero failed out of 370** SWF/AVM2/codec tests.
Previous v0.2496 Bundled dependencies CI: Ubuntu, macOS and Android arm64
builds succeeded, Windows MSVC failed on GCC-specific atomics in
`worker_c.c` (job 160264903849). That portability failure is outstanding.
The documentation checker still reports pre-existing stale links outside
this change; unrelated automatic updates were omitted.

R03/R04 remain in progress. This implements sign extension, not domainMemory
loads/stores, Vector or their compiler lowering. Rendering hints are not a
claim of GPU acceleration. Linux x86-64 native JIT verified locally;
other architecture and player-version oracle testing remains outstanding.

## 0.2496 — R01/R02: declaring ABC plan version and regression audit

The [plan container version](../src/avm2/initializer.hpp#L414) is set by the
[parser](../src/swf/parser.cpp#L117), transferred to its [domain](../src/avm2/domain_resource.cpp#L99)
and retained in [worker copies](../src/avm2/worker_plans.cpp#L327).
The domain rejects unknown versions. This is a prerequisite for future
versioned class/API checks; the Player 10.0/10.1 catalogues are not yet added.
The [mixed version test](../tests/avm2_container_versions.cpp) loads SWF 9
and 10 in either order, checks independent plans after GC, and verifies JIT
entry statistics. The [worker test](../tests/avm2_worker_values.cpp) checks
the declaring version of the active worker plan; six variants, two versions
and both engines (24 local transport runs), with native entry and no fallback.

Extended Linux x86-64 Release player-images build, without StyxRPC:
**353 passed, 16 skipped, zero failed out of 369** SWF/AVM2/codec programs.
The first run revealed the missing skip rule for desktop toolbar without
external SWF/font and a stale expectation of unsupported child streams
(reproduced against the v0.2494 library). The updated test verifies root-only
muting, actual child PCM delivery and rejection of malformed child PCM.
The toolbar without fixtures is skipped, not counted as passed.

After the R03 player-images configuration:

```sh
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_avm2_container_versions flashvm_tests_avm2_worker_values \
  flashvm_tests_swf_muted_stream_import
ctest --test-dir build-r03 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_)' -j8 --output-on-failure
```

For the broad run, first build all matching test targets (or the full project).
The 16 skips reflect missing external SWFs, tooling or host capabilities.
Full multi-project build, physical devices, other ABIs, API catalogues and
R03 remain open.

## 0.2495 — first part of R03: DefineBitsJPEG4

R01 and R02 remain in progress; R03 has started. The shared
[parser](../src/swf/parser.cpp) and [AVM2 tag profile](../src/swf/avm2_profile.cpp)
admit tag 90 for SWF 10; the [bitmap decoder](../src/swf/bitmap.cpp) validates
the eight-byte header, offset and one exact zlib alpha stream after JPEG.
Embedded PNG/GIF use their own alpha, without a separate alpha stream.
A nonzero JPEG DeblockParam returns unsupported: the deblocking filter is
not implemented. For PNG/GIF the field does not apply.
AVM1 admission and the other new tags are unchanged.

The [JPEG4 test](../tests/image_codecs_swf_jpeg4.cpp) checks all truncated
resource prefixes, versions, budgets, JPEG/PNG/GIF, textured shape alpha
pixels, FWS/CWS, transactional import and JIT native entries without
fallback. Linux x86-64 player-images: JPEG4, JPEG2/3 and PNG/GIF all passed
(3/3). Physical devices, other ABIs and nonzero JPEG deblocking are unverified.

```sh
cmake -S flashVM -B build-r03 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_image_codecs_swf_jpeg4 flashvm_tests_image_codecs_swf_jpeg \
  flashvm_tests_image_codecs_swf_png_gif
ctest --test-dir build-r03 -R '^flashvm_tests_image_codecs_swf_(jpeg4|jpeg|png_gif)$' --output-on-failure
```

## 0.2494 — initial audit and version admission

Base: master 2fc97b47e8679bb49da50e1f94a81cd20dce3b7f.

| Series | Status | Evidence / remaining work |
| --- | --- | --- |
| R01 | In progress | Initial Linux x86-64 Release player-jit build identified stale shape-reader test calls after the SWF version parameter was introduced. Pass the original SWF 8 version explicitly to preserve the reserved-bit tests. Full baseline and other ABIs/physical devices still need a clean run. |
| R02 | In progress | AVM2 SWF 10 accepts the existing checked ABC and tag profile without requiring a Shape4 winding flag; AVM1 admission remains unchanged. Future container versions are unsupported before decompression. Versioned Player 10.0/10.1 API catalogues, domain version gates and mixed-version libraries remain open. |
| R03–R25 | Open | See the roadmap. No full SWF 10, SWF 13, Stage3D or Player 13 compatibility claim. |

The [SWF parser](../src/swf/parser.cpp) now separates the AVM2 and AVM1
admission boundaries. An accepted file still requires the existing ABC
verification and tag admission: changing the header is not a feature test.
The [ABC playback test](../tests/avm2_abc.cpp) exercises both SWF 9 and 10
with FWS/CWS, a detached movie, reload, invalid ABC and an instruction budget.
The [scalar test](../tests/avm2_scalar.cpp) checks 86 trace values for each
version, malformed methods, rejection of future versions, and native-entry
statistics. It passed in both interpreter and real native JIT on Linux x86-64,
with zero JIT fallback. The [AVM1 timeline test](../tests/swf_movieclip_timeline.cpp)
preserves rejection of an ordinary SWF 10 AVM1 movie.

Reproduction from the repository root, with CMake and Ninja installed:

```sh
cmake -S flashVM -B build-r02 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-r02 --parallel 8 --target \
  flashvm_tests_avm2_scalar flashvm_tests_avm2_abc \
  flashvm_tests_swf_movieclip_timeline flashvm_tests_swf_bitmap_allocation \
  flashvm_tests_swf_shape4_errors
ctest --test-dir build-r02 -R '^flashvm_tests_(avm2_scalar|avm2_abc|swf_movieclip_timeline|swf_bitmap_allocation|swf_shape4_errors)$' --output-on-failure
```

All five selected tests passed. All 30 modified ABC and shape-test
programs were also built and passed (31 unique programs with the AVM1 timeline).
The documentation checker found stale anchors from earlier changes; the
unrelated bulk refresh is deferred to a separate change. This headless build excludes image codecs,
media and fonts; it is not a physical device or GPU validation.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_abc_numeric` | function | [src/avm2/handlers.cpp:99](../src/avm2/handlers.cpp#L99) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `fvm_scene3d_clip_get_pose` | function | [include/flashvm/scene3d.h:134](../include/flashvm/scene3d.h#L134) |
| `fvm_scene3d_clip_relative_pose` | function | [include/flashvm/scene3d.h:362](../include/flashvm/scene3d.h#L362) |
| `fvm_scene3d_clip_set_pose` | function | [include/flashvm/scene3d.h:126](../include/flashvm/scene3d.h#L126) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_world_pose` | function | [include/flashvm/scene3d.h:148](../include/flashvm/scene3d.h#L148) |
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:77](../include/flashvm/scene3d.h#L77) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:70](../include/flashvm/scene3d.h#L70) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:87](../include/flashvm/scene3d.h#L87) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
