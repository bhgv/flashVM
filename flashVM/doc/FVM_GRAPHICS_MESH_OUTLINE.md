# fvm_graphics_mesh_outline

[Русский](FVM_GRAPHICS_MESH_OUTLINE.ru.md) · [Mesh API](FVM_GRAPHICS_MESH_BUILD.md) · [C89 tutorial](../examples/embedding/graphics_mesh/README.md) · [Draw API](FVM_GRAPHICS_MESH_DRAW.md)

```c
FVM_Result fvm_graphics_mesh_outline(
    const FVM_GraphicsMesh *mesh, FVM_Path **out);
```

[Declaration](../include/flashvm/graphics_mesh.h#L86) · [Implementation](../src/capi/graphics_mesh.cpp#L261)

Given a borrowed valid mesh, return a new owned path with four commands per surviving triangle: MOVE, LINE, LINE, CLOSE. Normalize negative orientation to positive screen-space winding while preserving triangle order. Nonzero fill then represents the solid union, including overlaps with reversed original winding. UVT is not carried into the path.

FVM_OK: caller owns the path; mesh remains untouched. FVM_INVALID_ARGUMENT for invalid input and FVM_OUT_OF_MEMORY for failed allocation; preserve out on error. Use fvm_path_destroy to release the result. Can be used for solid masks and hit geometry. No per-triangle alpha, texture rasterization, antialiasing edge ownership or stroke semantics is asserted.
