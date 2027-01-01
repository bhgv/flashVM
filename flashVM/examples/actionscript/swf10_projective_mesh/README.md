# Projected bitmap triangles: Matrix3D and UV

With the native compiler, build `flashvm_tests_avm2_timeline` and `flashvm_tests_avm2_graphics_projective_mesh_render`. From the build directory run `ctest -R "projective_mesh|as3_vector_calls" --output-on-failure`. [MeshCamera](MeshCamera.as) combines local UVT with camera depth. [VectorCalls](VectorCalls.as) demonstrates single evaluation, identity, unsigned conversion and immediate selectors. The conversion accepts one type argument and one operand. Use Object for local references to these vectors until parameterized annotations are available.

[Русский](README.ru.md) · [Source](GraphicsProjectiveMeshTutorial.as) · [C projection API](../../../doc/FVM_GRAPHICS_MESH_PROJECT_DEVICE.md)

The lesson draws a four-color 2 × 2 bitmap on a tilted square. Local x increases world depth; the right edge shrinks in screen space while the bitmap stays attached to the local triangles.

## Build and run

From the repository root, use the pinned ASC and Java instructions in [SWF10 geometry](../swf10_geometry/README.md).

```sh
cmake -S flashVM -B build-r04 -G Ninja -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-r04 --target flashvm_tests_avm2_timeline flashvm_tests_avm2_graphics_projective_mesh_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_projective_mesh/GraphicsProjectiveMeshTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_projective_mesh_render flashVM/tests/fixtures/avm2/graphics_projective_mesh/GraphicsProjectiveMeshMovie.as
```

1. Build four texels with BitmapData.setPixel.
2. Set focal length and projection center. Matrix3D increases z by 2.5 per local x unit.
3. Draw two indexed triangles with four normalized UV pairs. No need to compute reciprocal depth in AS3.
4. Timeline verifies the [trace](GraphicsProjectiveMeshTutorial.trace.txt); the independent fixture verifies pixels, UVT, viewport and near clipping, mask and detached rendering in interpreter/JIT.

| API | Purpose |
|---|---|
| [Graphics.drawTriangles](../../../doc/AVM2_GRAPHICS_DRAWTRIANGLES.md) | Local indexed triangles and UV/UVT. |
| [Projective Stage rendering](../../../doc/AVM2_SPATIAL_RENDER.md) | Matrix3D/camera and projection. |
| [fvm_graphics_mesh_project_device](../../../doc/FVM_GRAPHICS_MESH_PROJECT_DEVICE.md) | Shared clipping and interpolation C ABI. |

SWF 10 normal display-list rendering, not GPU Stage3D. Nearest sampling is intentional; the physical Flash near plane and anti-aliasing are not certified.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_project_device` | function | [include/flashvm/graphics_mesh.h:121](../../../include/flashvm/graphics_mesh.h#L121) |
<!-- source-links:end -->
