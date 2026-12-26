# fvm_graphics_mesh_sample

[Русский](FVM_GRAPHICS_MESH_SAMPLE.ru.md) · [Mesh ownership](FVM_GRAPHICS_MESH_BUILD.md) · [C89 tutorial](../examples/embedding/graphics_mesh/README.md) · [Draw API](FVM_GRAPHICS_MESH_DRAW.md)

## Query

```c
FVM_Result fvm_graphics_mesh_sample(
    const FVM_GraphicsMesh *mesh, size_t triangle,
    double x, double y, FVM_GraphicsMeshSample *out);
```

[Declaration](../include/flashvm/graphics_mesh.h#L79) · [Implementation](../src/capi/graphics_mesh.cpp#L187)

mesh is a borrowed valid mesh, triangle is a surviving index, x and y are bounded finite local pixel coordinates, out is a non-null sample slot. Return [FVM_OK](../include/flashvm/flashvm.h#L44) with inside=0 and all other fields zero for a point outside. For a covered point, return inside=1, weights in original vertex order, u,v,t. Edges count as inside; this is a geometric query, not a top-left rasterization rule.

With barycentric weights w0,w1,w2, compute T = sum(wi*ti), U = sum(wi*ti*ui)/T, V = sum(wi*ti*vi)/T. Two-component UV has ti=1 and therefore affine interpolation. No UV gives U=V=0, T=1. UVT remains normalized texture-coordinate space; sampling texels, wrapping and filtering are separate.

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid mesh/index/position/slot or unrepresentable arithmetic; preserves out. O(1), no VM/GC or allocation. Tests independently evaluate a 13×13 grid on a right triangle in both orientations.

Exact near-degenerate predicates and half-open edge rasterization are not certified. No Stage3D semantics.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_sample` | function | [include/flashvm/graphics_mesh.h:81](../include/flashvm/graphics_mesh.h#L81) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_GraphicsMeshSample` | struct | [include/flashvm/graphics_mesh.h:47](../include/flashvm/graphics_mesh.h#L47) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
