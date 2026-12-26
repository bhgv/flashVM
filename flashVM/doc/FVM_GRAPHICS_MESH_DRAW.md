# fvm_graphics_mesh_draw

[Русский](FVM_GRAPHICS_MESH_DRAW.ru.md) · [Mesh ownership](FVM_GRAPHICS_MESH_BUILD.md) · [UVT sample](FVM_GRAPHICS_MESH_SAMPLE.md) · [Detached recording](FVM_MOVIE_RASTER_MESH.md) · [C89 pixel tutorial](../examples/embedding/graphics_mesh_draw/README.md)

## API

```c
FVM_Result fvm_graphics_mesh_draw(
    const FVM_GraphicsMesh *mesh, FVM_RasterSurface *dst,
    FVM_RasterColor solid, const FVM_BitmapPaint *bitmap,
    unsigned long max_work);
```

[Declaration](../include/flashvm/graphics_mesh.h#L96) · [Implementation](../src/capi/graphics_mesh_draw.cpp#L130) · [Pixel regression](../tests/avm2_graphics_mesh_draw.cpp)

| Parameter | Meaning |
|---|---|
| mesh | Borrowed validated mesh; x/y in destination pixels. |
| dst | Borrowed writable straight RGBA surface, up to 4096², pitch at least 4×width and pitch×height at most INT_MAX. |
| solid | Straight RGBA source when bitmap is null. |
| bitmap | Optional borrowed [FVM_BitmapPaint](../include/flashvm/bitmap_paint.h#L10); source surface, repeat, smoothing and channel multiply/add apply; matrix ignored. Every drawn triangle must carry UV or UVT. |
| max_work | Positive bound on sum of clipped triangle bounding-box pixel counts, at most [FVM_GRAPHICS_MESH_MAX_RASTER_WORK](../include/flashvm/graphics_mesh.h#L21) (33,554,432). |

## Behavior and result

The renderer samples pixel centers, includes only the top/left boundary and handles either orientation. Two adjacent triangles sharing identical vertices cover a common edge once. Overlapping triangles are composited in source order using straight-alpha over. For texture use normalized U/V times the source width/height; UV is affine, UVT perspective-correct. [Device-space projection](FVM_GRAPHICS_MESH_PROJECT_DEVICE.md) clips and converts UV or UVT before draw. Coverage and interpolation share the same edge values; opposite shared edges evaluate using canonical endpoint order. Nearest or alpha-aware bilinear filtering and wrap/edge extension use the existing bitmap-paint sampler.

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes active destination bytes only, leaving row padding intact. Empty/fully clipped collections are no-ops in a graphics profile. Input/output aliasing is safe: the original source bytes are read until publication. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects invalid surface/style/mesh or missing UV. [FVM_ERROR](../include/flashvm/flashvm.h#L45) rejects the work limit; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) reports staging allocation failure. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) is returned in a no-graphics profile after validation. On error the destination remains unchanged.

## Scope

This is a device-space reference C API, not an AS3 method, not a retained display-list renderer and not Stage3D. No edge antialiasing, MSAA, gradients, strokes, clipping masks or world transformation. Full destination-size temporary buffer; bounded but not a hardware performance claim. Exact near-degenerate predicates are not certified.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_BitmapPaint` | struct | [include/flashvm/bitmap_paint.h:10](../include/flashvm/bitmap_paint.h#L10) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_mesh_draw` | function | [include/flashvm/graphics_mesh.h:98](../include/flashvm/graphics_mesh.h#L98) |
| `FVM_GRAPHICS_MESH_MAX_RASTER_WORK` | macro / define | [include/flashvm/graphics_mesh.h:21](../include/flashvm/graphics_mesh.h#L21) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_RasterColor` | struct | [include/flashvm/raster.h:33](../include/flashvm/raster.h#L33) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
