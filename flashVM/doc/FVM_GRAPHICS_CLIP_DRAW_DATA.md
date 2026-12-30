# fvm_graphics_clip_draw_data

[Русский](FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md) · [AS3 records](AVM2_SWF10_GRAPHICS_DATA.md) · [Tutorial](../examples/actionscript/swf10_draw_graphics_data/README.md)

```c
FVM_Result fvm_graphics_clip_draw_data(FVM_Context *context, FVM_Object *clip,
    FVM_Object *records, unsigned int swf_version);
```

| Argument | Meaning |
|---|---|
| context | Live owner context, same thread as the embedding VM. |
| clip | Native retained display clip owned by context. |
| records | Exact same-context managed Vector of IGraphicsData. Caller keeps it alive. |
| swf_version | Calling movie level, at least 10. |

Accepts GraphicsPath, GraphicsTrianglePath, GraphicsSolidFill, GraphicsBitmapFill, GraphicsGradientFill, GraphicsShaderFill, GraphicsStroke, GraphicsEndFill; each is processed in list order. SolidFill selects color (low 24 bits) and alpha (clamped to [0,1], NaN becomes 0). [BitmapFill](AVM2_SWF10_GRAPHICS_BITMAP_FILL.md) snapshots the affine matrix and flags while retaining live image pixels. [GradientFill](AVM2_SWF10_GRAPHICS_GRADIENT_FILL.md) copies stops, matrix and selectors from the exact live record; all three arrays require own numeric elements. [GraphicsStroke](AVM2_SWF10_GRAPHICS_STROKE.md) selects width, selectors and nested solid/gradient/bitmap/shader stroke paint independently of the shape fill. Null fill or NaN thickness disables the pen. EndFill ends the current fill. Paths use current pen and winding; triangles use the existing mesh decoder and local culling. Null path vectors are equivalent to empty; a completely empty mesh record does nothing. An explicit empty index vector selects no triangles. Null records, incompatible types and inconsistent geometry fail.

The C ABI snapshots commands, mesh numbers and gradient stops rather than keeping mutable AS3 arrays. Typed record fields are accessed directly without any ActionScript call. The native operation copies the current retained state and the path-slot table, reuses existing immutable path objects, and stages new parts. Only on full success are the maps exchanged, preserving the original state/table identities. On an error no new geometry, pen position, or style is published. Shared work accounting covers records, nested fills and numeric values; limits are 4096 records and 1048576 numeric values across the list, in addition to the per-path/mesh limits.

| Result | Meaning |
|---|---|
| [FVM_OK](../include/flashvm/flashvm.h#L44) | Entire list applied. |
| [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) | Wrong context/type, invalid record/geometry or per-record input cap. |
| [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) | SWF below 10, or unsupported native path/mesh feature. |
| [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) | Native allocation or aggregate bound failed. |
| [FVM_ERROR](../include/flashvm/flashvm.h#L45) | Shared execution work limit or cancellation. |

See [declaration](../include/flashvm/graphics_data.h#L29), [implementation](../src/capi/graphics_data_clip.cpp#L233), [path decoder](../src/capi/graphics_data_clip.cpp#L90), [mesh decoder](../src/capi/graphics_data_clip.cpp#L129), and [AS3 method dispatcher](../src/avm2/graphics.cpp#L129). Both interpreter and JIT use that dispatcher and the same C ABI. [Native regression](../tests/avm2_graphics_path_vector.cpp) tests the C boundary; [SWF fixture](../tests/fixtures/avm2/graphics_data_draw/GraphicsDataDrawMovie.as) tests AS3 publication and error rollback.

The all-or-nothing malformed-input policy is a FlashVM guarantee, not a physical Flash Player behavior claim. Explicit bitmap meshes now use [bounded device projection](FVM_GRAPHICS_MESH_PROJECT_DEVICE.md) under Matrix3D. Other record classes, readGraphicsData, screen-dependent perspective strokes and Stage3D remain open. Normal-width stroke coverage is [projected before drawing](FVM_PATH_STROKE_OUTLINE.md). Ordinary world-perspective bitmap/gradient contours use [inverse paint mapping](FVM_PROJECTIVE_PAINT.md).

[Direct and detached raster regression](../tests/avm2_graphics_data_render.cpp) compares ten RGB and alpha probes in two host views, including the original paint after a failed batch.

[GraphicsShaderFill](AVM2_SWF10_GRAPHICS_SHADER_FILL.md) snapshots program, uniforms, bindings and an affine matrix; malformed shader records reject the entire batch.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_clip_draw_data` | function | [include/flashvm/graphics_data.h:29](../include/flashvm/graphics_data.h#L29) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
