# fvm_graphics_clip_draw_triangles and fvm_graphics_clip_append_mesh

[Русский](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.ru.md) · [Numeric decoder](FVM_GRAPHICS_MESH_BUILD.md) · [AS3 binding](AVM2_GRAPHICS_DRAWTRIANGLES.md)

Publish triangles in the current drawing style of a native clip. The interpreter, JIT and embedding host use the same C ABI; the calls do not execute script callbacks.

```c
#include <flashvm/graphics_mesh.h>

FVM_Result fvm_graphics_clip_append_mesh(
    FVM_Context *context, FVM_Object *clip,
    const FVM_GraphicsMesh *mesh);
FVM_Result fvm_graphics_clip_draw_triangles(
    FVM_Context *context, FVM_Object *clip,
    const double *vertices, size_t coordinate_count,
    const long *indices, size_t index_count,
    const double *uvt, size_t uvt_count,
    unsigned int culling, unsigned int swf_version);
```

| Function | Declaration | Implementation |
|---|---|---|
| append_mesh | [Header](../include/flashvm/graphics_mesh.h#L113) | [Source](../src/capi/graphics_path_clip.cpp#L278) |
| draw_triangles | [Header](../include/flashvm/graphics_mesh.h#L118) | [Source](../src/capi/graphics_path_clip.cpp#L292) |

| Parameter | Contract |
|---|---|
| context, clip | Existing context and same-context native drawing clip; owner thread only. Keep the clip rooted according to the host GC contract. |
| mesh | Borrowed validated numeric mesh; caller retains ownership. |
| vertices, coordinate_count | Local pixel x/y pairs; count is number of doubles, not of vertices. |
| indices, index_count | Optional signed index triples. Null means consecutive triples; non-null with zero count means empty. |
| uvt, uvt_count | Optional 2 or 3 numeric fields per vertex (UV or UVT). Null means ordinary paint coordinates. |
| culling, swf_version | As in [mesh build](FVM_GRAPHICS_MESH_BUILD.md): local y-down orientation; SWF 10 or later. |

All geometry and indices are validated before publication. A nonempty admitted mesh creates a new retained part and resets the active part, leaving the pen cursor unchanged; an empty mesh is a no-op. On failure no new part is published. A retained solid/explicit bitmap mesh stores a numerical snapshot of admitted triangles; a live BitmapData reference follows the existing paint ownership model. The caller can release all numeric inputs after return.

[FVM_OK](../include/flashvm/flashvm.h#L44) means retained (or empty). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers invalid context/clip/geometry; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) covers unavailable numeric or paint features; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) covers allocation/storage limits. Flattened retention additionally bounds admitted triangles to 21,845 (and existing path and command limits also apply). Unpublished managed allocations may later be reclaimed by GC.

Render in an affine view through [device reconstruction](../src/standard/movieclip_mesh.cpp#L73), [shared raster](FVM_GRAPHICS_MESH_DRAW.md) and [detached recording](FVM_MOVIE_RASTER_MESH.md). Geometry is preserved under mirroring. Solid or explicit UV/UVT bitmap fills use per-triangle compositing; ordinary bitmap/gradient fills without explicit UV use the retained outline. A filled explicit-UV gradient is unsupported. World perspective for explicit bitmap meshes uses [device projection](FVM_GRAPHICS_MESH_PROJECT_DEVICE.md). The solid projected path/sink uses outline coverage instead of per-triangle blending; non-mesh bitmap/gradient fills use [inverse mapping](FVM_PROJECTIVE_PAINT.md). No AA guarantee or historical error equivalence.

[C89 retained tutorial](../examples/embedding/graphics_triangles/README.md) · [AS3 walkthrough](../examples/actionscript/swf10_graphics_triangles/README.md) · [Direct/recorded pixel regression](../tests/avm2_graphics_triangles_render.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `fvm_graphics_clip_append_mesh` | function | [include/flashvm/graphics_mesh.h:131](../include/flashvm/graphics_mesh.h#L131) |
| `fvm_graphics_clip_draw_triangles` | function | [include/flashvm/graphics_mesh.h:136](../include/flashvm/graphics_mesh.h#L136) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
