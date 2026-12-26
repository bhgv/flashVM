# fvm_graphics_mesh_copy_affine

[Русский](FVM_GRAPHICS_MESH_COPY_AFFINE.ru.md) · [Mesh ownership](FVM_GRAPHICS_MESH_BUILD.md) · [Detached mesh](FVM_MOVIE_RASTER_MESH.md) · [C89 tutorial](../examples/embedding/graphics_mesh_transform/README.md)

```c
FVM_Result fvm_graphics_mesh_copy_affine(
    const FVM_GraphicsMesh *mesh, const FVM_Affine *matrix,
    FVM_GraphicsMesh **out);
```

[Declaration](../include/flashvm/graphics_mesh.h#L106) · [Implementation](../src/capi/graphics_mesh.cpp#L319) · [Regression](../tests/avm2_graphics_mesh_record.cpp)

Copy a borrowed validated mesh into a new owned mesh. Apply the matrix to every x/y in double precision; keep UV, T, original indices and source triangle ordinal. The signed area is recomputed. A mirror reverses the sign without reapplying local culling. Exactly degenerate transformed triangles are discarded. Matrix coefficients and results must be finite within ±1,000,000.

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes a new mesh, even if empty; destroy it with [fvm_graphics_mesh_destroy](../include/flashvm/graphics_mesh.h#L72). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid inputs or unrepresentable coordinate; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for failed allocation. Errors preserve out. Inputs are borrowed only during the call. No VM, graphics backend or context. This is affine, not perspective/world projection.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `fvm_graphics_mesh_copy_affine` | function | [include/flashvm/graphics_mesh.h:108](../include/flashvm/graphics_mesh.h#L108) |
| `fvm_graphics_mesh_destroy` | function | [include/flashvm/graphics_mesh.h:72](../include/flashvm/graphics_mesh.h#L72) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
