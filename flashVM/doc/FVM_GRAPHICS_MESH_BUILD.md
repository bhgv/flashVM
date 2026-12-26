# fvm_graphics_mesh_build

[Русский](FVM_GRAPHICS_MESH_BUILD.ru.md) · [UVT query](FVM_GRAPHICS_MESH_SAMPLE.md) · [Solid outline](FVM_GRAPHICS_MESH_OUTLINE.md) · [Affine copy](FVM_GRAPHICS_MESH_COPY_AFFINE.md) · [Draw API](FVM_GRAPHICS_MESH_DRAW.md) · [C89 tutorial](../examples/embedding/graphics_mesh/README.md)

## Purpose

Copy and validate the numeric inputs of the AS3 Graphics.drawTriangles bridge. The mesh contains only surviving, nondegenerate triangles, with independent vertex and texture-coordinate storage. Coordinates are local pixels, y down; positive signed area is clockwise. No graphics device, context or AVM is needed.

```c
#include <flashvm/graphics_mesh.h>

FVM_Result fvm_graphics_mesh_build(
    const double *vertices, size_t coordinate_count,
    const long *indices, size_t index_count,
    const double *uvt, size_t uvt_count,
    unsigned int culling, unsigned int swf_version,
    FVM_GraphicsMesh **out);
void fvm_graphics_mesh_destroy(FVM_GraphicsMesh *mesh);
size_t fvm_graphics_mesh_count(const FVM_GraphicsMesh *mesh);
FVM_Result fvm_graphics_mesh_get(
    const FVM_GraphicsMesh *mesh, size_t triangle,
    FVM_GraphicsMeshTriangle *out);
```

[Declaration](../include/flashvm/graphics_mesh.h#L64) · [Implementation](../src/capi/graphics_mesh.cpp#L59) · [Regression](../tests/avm2_graphics_mesh.cpp)

## Parameters

| Parameter | Contract |
|---|---|
| vertices, coordinate_count | Contiguous xy pairs, maximum 65,536 vertices. Count is doubles, not vertices. Coordinates within ±1,000,000. Null only for count zero. |
| indices, index_count | Optional signed long triples, all indices in [0, vertex_count). Null and zero count means consecutive triples; non-null pointer with zero count means no triangles. Maximum 65,535 input triangles. |
| uvt, uvt_count | Null with count zero means no mapping. Otherwise exact 2 or 3 doubles per vertex (u,v[,t]); finite within ±1,000,000, t strictly positive. |
| culling | NONE=0, POSITIVE=1 (discard clockwise), NEGATIVE=2 (discard counterclockwise). |
| swf_version | At least SWF 10. |
| out | Address of output slot; unchanged on failure. |

All source coordinates and indices are checked even if a triangle would be culled or degenerate. Exactly zero signed area is skipped. Output preserves order of surviving source triangles. UVT values are not clamped to [0,1], permitting repeating texture sampling.

## Result and ownership

[FVM_OK](../include/flashvm/flashvm.h#L44) returns a new owned mesh. Call [fvm_graphics_mesh_destroy](../include/flashvm/graphics_mesh.h#L72) even when empty. [fvm_graphics_mesh_count](../include/flashvm/graphics_mesh.h#L73) returns the surviving count (zero for null); [fvm_graphics_mesh_get](../include/flashvm/graphics_mesh.h#L74) copies a triangle by surviving index into the supplied structure. Each triangle retains its source ordinal, three original indices, signed twice-area and uv_components (0, 2 or 3). Absent UV uses u=v=0 and t=1; two-component UV uses t=1.

Errors: [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid inputs/index/count/limit, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for SWF below 10, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for allocation. Failed build/get preserve output. Borrowed inputs only need to live during build.

The positive-T requirement, bounds, exact counts and zero-area rule are FlashVM numeric safety policies; historical malformed-input behavior needs a separate oracle. The numbers are not a Stage3D mesh, and this standalone build API does not execute AS3; [drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.md) calls it through the [clip C API](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.md). A separate [reference raster](FVM_GRAPHICS_MESH_DRAW.md) can draw it in device pixels.

Historical orientation contract: [Adobe AS3 Developer's Guide, Using triangles for 3D effects](https://help.adobe.com/en_US/as3/dev/as3_devguide.pdf#page=383).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:66](../include/flashvm/graphics_mesh.h#L66) |
| `fvm_graphics_mesh_count` | function | [include/flashvm/graphics_mesh.h:73](../include/flashvm/graphics_mesh.h#L73) |
| `fvm_graphics_mesh_destroy` | function | [include/flashvm/graphics_mesh.h:72](../include/flashvm/graphics_mesh.h#L72) |
| `fvm_graphics_mesh_get` | function | [include/flashvm/graphics_mesh.h:74](../include/flashvm/graphics_mesh.h#L74) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_GraphicsMeshTriangle` | struct | [include/flashvm/graphics_mesh.h:37](../include/flashvm/graphics_mesh.h#L37) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
