# fvm_movie_raster_mesh

[Русский](FVM_MOVIE_RASTER_MESH.ru.md) · [Device raster API](FVM_GRAPHICS_MESH_DRAW.md) · [Affine mesh copy](FVM_GRAPHICS_MESH_COPY_AFFINE.md) · [C++98 tutorial](../examples/embedding/graphics_mesh_record/README.md)

```c
FVM_Result fvm_movie_raster_mesh(
    FVM_MovieRaster *job, const FVM_GraphicsMesh *mesh,
    FVM_RasterColor solid, const FVM_BitmapPaint *bitmap,
    unsigned long max_work);
```

[Internal C declaration](../src/render/movie_raster.h#L24) · [Implementation](../src/render/movie_raster.cpp#L287) · [Pixel regression](../tests/avm2_graphics_mesh_record.cpp)

Append a device-space mesh to the existing native movie-raster recording. job is an owner-created recording; mesh is borrowed; solid is the color without bitmap. Optional bitmap contains a borrowed RGBA surface and sampling/color options. Its matrix is ignored. max_work is the per-replay clipped candidate-pixel bound, as in fvm_graphics_mesh_draw.

Admission validates the mesh/style, allocates a private geometry copy and outline, charges the recording's shared copied-command budget for mesh and pixels, and snapshots all active texture rows. A failed admission publishes no command. Empty mesh is a no-op. No managed VM objects are retained. The source mesh and bitmap may be freed or changed after the call. A silhouette recording uses opaque mesh coverage. Replay calls the same raster C API, copying and shifting geometry if replay uses a cropped/tile-local origin.

Invalid inputs return FVM_INVALID_ARGUMENT; an exhausted recording budget or allocation fails with FVM_OUT_OF_MEMORY. Work exhaustion and unavailable graphics capability are reported during replay. This is an internal renderer C entry, not a standalone public C job constructor. Outline is for measurement only; existing outline cache keys and solid-only preview are declined for mesh. [Retained AS3 drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.md) records affine bitmap/solid fills through this API.
