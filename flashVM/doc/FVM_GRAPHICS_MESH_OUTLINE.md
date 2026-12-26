# fvm_graphics_mesh_outline

[Русский](FVM_GRAPHICS_MESH_OUTLINE.ru.md) · [Mesh API](FVM_GRAPHICS_MESH_BUILD.md) · [C89 tutorial](../examples/embedding/graphics_mesh/README.md) · [Draw API](FVM_GRAPHICS_MESH_DRAW.md)

```c
FVM_Result fvm_graphics_mesh_outline(
    const FVM_GraphicsMesh *mesh, FVM_Path **out);
```

[Declaration](../include/flashvm/graphics_mesh.h#L86) · [Implementation](../src/capi/graphics_mesh.cpp#L272)

Given a borrowed valid mesh, return a new owned path with four commands per surviving triangle: MOVE, LINE, LINE, CLOSE. Normalize negative orientation to positive screen-space winding while preserving triangle order. Nonzero fill then represents the solid union, including overlaps with reversed original winding. UVT is not carried into the path.

[FVM_OK](../include/flashvm/flashvm.h#L44): caller owns the path; mesh remains untouched. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid input and [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for failed allocation; preserve out on error. Use [fvm_path_destroy](../include/flashvm/path.h#L64) to release the result. Can be used for solid masks and hit geometry. No per-triangle alpha, texture rasterization, antialiasing edge ownership or stroke semantics is asserted.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_outline` | function | [include/flashvm/graphics_mesh.h:88](../include/flashvm/graphics_mesh.h#L88) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../include/flashvm/path.h#L64) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
