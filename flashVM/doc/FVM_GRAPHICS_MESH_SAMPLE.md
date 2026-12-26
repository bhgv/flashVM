# fvm_graphics_mesh_sample

[Русский](FVM_GRAPHICS_MESH_SAMPLE.ru.md) · [Mesh ownership](FVM_GRAPHICS_MESH_BUILD.md) · [C89 tutorial](../examples/embedding/graphics_mesh/README.md) · [Draw API](FVM_GRAPHICS_MESH_DRAW.md)

## Query

```c
FVM_Result fvm_graphics_mesh_sample(
    const FVM_GraphicsMesh *mesh, size_t triangle,
    double x, double y, FVM_GraphicsMeshSample *out);
```

[Declaration](../include/flashvm/graphics_mesh.h#L79) · [Implementation](../src/capi/graphics_mesh.cpp#L206)

mesh is a borrowed valid mesh, triangle is a surviving index, x and y are bounded finite local pixel coordinates, out is a non-null sample slot. Return FVM_OK with inside=0 and all other fields zero for a point outside. For a covered point, return inside=1, weights in original vertex order, u,v,t. Edges count as inside; this is a geometric query, not a top-left rasterization rule.

With barycentric weights w0,w1,w2, compute T = sum(wi*ti), U = sum(wi*ti*ui)/T, V = sum(wi*ti*vi)/T. Two-component UV has ti=1 and therefore affine interpolation. No UV gives U=V=0, T=1. UVT remains normalized texture-coordinate space; sampling texels, wrapping and filtering are separate.

FVM_INVALID_ARGUMENT for invalid mesh/index/position/slot or unrepresentable arithmetic; preserves out. O(1), no VM/GC or allocation. Tests independently evaluate a 13×13 grid on a right triangle in both orientations.

Exact near-degenerate predicates and half-open edge rasterization are not certified. No Stage3D semantics.
