# fvm_graphics_mesh_copy_affine

[Русский](FVM_GRAPHICS_MESH_COPY_AFFINE.ru.md) · [Mesh ownership](FVM_GRAPHICS_MESH_BUILD.md) · [Detached mesh](FVM_MOVIE_RASTER_MESH.md) · [C89 tutorial](../examples/embedding/graphics_mesh_transform/README.md)

```c
FVM_Result fvm_graphics_mesh_copy_affine(
    const FVM_GraphicsMesh *mesh, const FVM_Affine *matrix,
    FVM_GraphicsMesh **out);
```

[Declaration](../include/flashvm/graphics_mesh.h#L106) · [Implementation](../src/capi/graphics_mesh.cpp#L308) · [Regression](../tests/avm2_graphics_mesh_record.cpp)

Copy a borrowed validated mesh into a new owned mesh. Apply the matrix to every x/y in double precision; keep UV, T, original indices and source triangle ordinal. The signed area is recomputed. A mirror reverses the sign without reapplying local culling. Exactly degenerate transformed triangles are discarded. Matrix coefficients and results must be finite within ±1,000,000.

FVM_OK publishes a new mesh, even if empty; destroy it with fvm_graphics_mesh_destroy. FVM_INVALID_ARGUMENT for invalid inputs or unrepresentable coordinate; FVM_OUT_OF_MEMORY for failed allocation. Errors preserve out. Inputs are borrowed only during the call. No VM, graphics backend or context. This is affine, not perspective/world projection.
