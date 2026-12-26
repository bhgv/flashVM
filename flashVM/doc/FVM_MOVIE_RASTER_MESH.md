# fvm_movie_raster_mesh

[Русский](FVM_MOVIE_RASTER_MESH.ru.md) · [Device raster API](FVM_GRAPHICS_MESH_DRAW.md) · [Affine mesh copy](FVM_GRAPHICS_MESH_COPY_AFFINE.md) · [C++98 tutorial](../examples/embedding/graphics_mesh_record/README.md)

```c
FVM_Result fvm_movie_raster_mesh(
    FVM_MovieRaster *job, const FVM_GraphicsMesh *mesh,
    FVM_RasterColor solid, const FVM_BitmapPaint *bitmap,
    unsigned long max_work);
```

[Internal C declaration](../src/render/movie_raster.h#L24) · [Implementation](../src/render/movie_raster.cpp#L287) · [Pixel regression](../tests/avm2_graphics_mesh_record.cpp)

Append a device-space mesh to the existing native movie-raster recording. job is an owner-created recording; mesh is borrowed; solid is the color without bitmap. Optional bitmap contains a borrowed RGBA surface and sampling/color options. Its matrix is ignored. max_work is the per-replay clipped candidate-pixel bound, as in [fvm_graphics_mesh_draw](../include/flashvm/graphics_mesh.h#L98).

Admission validates the mesh/style, allocates a private geometry copy and outline, charges the recording's shared copied-command budget for mesh and pixels, and snapshots all active texture rows. A failed admission publishes no command. Empty mesh is a no-op. No managed VM objects are retained. The source mesh and bitmap may be freed or changed after the call. A silhouette recording uses opaque mesh coverage. Replay calls the same raster C API, copying and shifting geometry if replay uses a cropped/tile-local origin.

Invalid inputs return [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47); an exhausted recording budget or allocation fails with [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Work exhaustion and unavailable graphics capability are reported during replay. This is an internal renderer C entry, not a standalone public C job constructor. Outline is for measurement only; existing outline cache keys and solid-only preview are declined for mesh. [Retained AS3 drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.md) records affine bitmap/solid fills and [projected explicit bitmap meshes](FVM_GRAPHICS_MESH_PROJECT_DEVICE.md) through this API.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_BitmapPaint` | struct | [include/flashvm/bitmap_paint.h:10](../include/flashvm/bitmap_paint.h#L10) |
| `fvm_graphics_mesh_draw` | function | [include/flashvm/graphics_mesh.h:98](../include/flashvm/graphics_mesh.h#L98) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movie_raster_mesh` | function | [src/render/movie_raster.cpp:287](../src/render/movie_raster.cpp#L287) |
| `FVM_MovieRaster` | struct | [src/render/movie_raster.cpp:107](../src/render/movie_raster.cpp#L107) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_RasterColor` | struct | [include/flashvm/raster.h:33](../include/flashvm/raster.h#L33) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
