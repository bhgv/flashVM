# fvm_graphics_mesh_project_device

[Русский](FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md) · [C89 tutorial](../examples/embedding/graphics_mesh_project/README.md) · [AS3 tutorial](../examples/actionscript/swf10_projective_mesh/README.md)

```c
FVM_Result fvm_graphics_mesh_project_device(
    const FVM_GraphicsMesh *mesh, const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, const FVM_Affine *stage_to_device,
    const FVM_PathBounds *viewport, double near_depth,
    unsigned long max_work, FVM_GraphicsMesh **out);
```

[Declaration](../include/flashvm/graphics_mesh.h) · [Implementation](../src/capi/graphics_mesh_project.cpp#L344) · [Numeric and raster regression](../tests/graphics_mesh_project.cpp)

Project the already validated, locally culled mesh into device pixels. No VM, JIT or graphics backend is required for this computation. In normal Stage rendering the retained AS3 geometry reaches this single native C entry regardless of execution mode.

| Argument | Contract |
|---|---|
| mesh | Borrowed validated mesh, built by [fvm_graphics_mesh_build](FVM_GRAPHICS_MESH_BUILD.md). |
| world | Borrowed world matrix, in Flash column-major order. |
| camera | Borrowed projection center and positive focal length. |
| stage_to_device | Borrowed finite host affine, applied before division. |
| viewport | Finite nonempty device rectangle, coordinates within ±1,000,000. |
| near_depth | Finite positive threshold for normalized homogeneous depth, not a physical distance. |
| max_work | Visits, generated points and fan triangles; 1..[FVM_GRAPHICS_MESH_MAX_PROJECT_WORK](../include/flashvm/graphics_mesh.h#L22) (4,194,304). |
| out | Receives an independently owned mesh; unchanged on error. |

## Texture coordinates and clipping

For each original vertex, write homogeneous device position (X,Y,D), and local attributes (uT,vT,T). Ordinary UV means T=1. Clip against D ≥ near_depth and the four viewport planes using linear interpolation of all six quantities. After clipping, divide X,Y by D, recover U=uT/T and V=vT/T, and store the new interpolation weight proportional to T/D. All weights in a clipped polygon use the same positive normalization, so the common scale cancels in [mesh sampling](FVM_GRAPHICS_MESH_SAMPLE.md).

A clipped convex polygon is triangulated in original order. Source triangle IDs survive; new edge vertices have index ULONG_MAX. The output texture dimension is three for either UV or UVT input; untextured meshes retain zero components. Do not apply local culling again after projection. Fully hidden and degenerate triangles produce no geometry. The top-left raster and UVT interpolation use the very same edge evaluation; canonical endpoint order in clipping and coverage prevents opposite evaluations of a shared edge from disagreeing through floating-point cancellation, including FMA.

## Result and ownership

- [FVM_OK](../include/flashvm/flashvm.h#L44): new mesh, possibly empty; release with [fvm_graphics_mesh_destroy](../include/flashvm/graphics_mesh.h#L72).
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid pointer/value, invalid viewport or projection, unrepresentable or underflowing interpolation.
- [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48): clipping work/capacity exhausted.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): allocation or output triangle bound (65,535) exhausted.

Inputs can be released immediately after success. Feed the mesh to [fvm_graphics_mesh_draw](FVM_GRAPHICS_MESH_DRAW.md) or the [detached recording](FVM_MOVIE_RASTER_MESH.md). This is the bounded SWF10 normal Stage path for explicit bitmap UV/UVT, not Stage3D (see [ordinary perspective paint](FVM_PROJECTIVE_PAINT.md) separately); no depth buffer, shader, exact historical near-plane/AA equivalence is promised.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:66](../include/flashvm/graphics_mesh.h#L66) |
| `fvm_graphics_mesh_destroy` | function | [include/flashvm/graphics_mesh.h:72](../include/flashvm/graphics_mesh.h#L72) |
| `fvm_graphics_mesh_draw` | function | [include/flashvm/graphics_mesh.h:98](../include/flashvm/graphics_mesh.h#L98) |
| `FVM_GRAPHICS_MESH_MAX_PROJECT_WORK` | macro / define | [include/flashvm/graphics_mesh.h:22](../include/flashvm/graphics_mesh.h#L22) |
| `fvm_graphics_mesh_project_device` | function | [include/flashvm/graphics_mesh.h:121](../include/flashvm/graphics_mesh.h#L121) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
