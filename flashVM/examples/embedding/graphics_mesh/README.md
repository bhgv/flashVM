# C89 tutorial: triangle culling and UVT

[Русский](README.ru.md) · [main.c](main.c) · [Mesh reference](../../../doc/FVM_GRAPHICS_MESH_BUILD.md)

## Build and run

From the flashVM component directory:

```sh
cmake -S . -B build-mesh -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-mesh --target flashvm_examples_embedding_graphics_mesh_main
ctest --test-dir build-mesh -R '^flashvm_examples_embedding_graphics_mesh_main$' -V
```

## Walkthrough

1. Four vertices define a 10×10 local square, two index triples have opposite orientation.
2. Build no-cull mesh with three texture-coordinate components per vertex. The second area is negative.
3. At local (2,3), the first triangle has weights 0.5, 0.2, 0.3. T=0.5+0.4+1.2=2.1; U=0.4/2.1, V=1.2/2.1.
4. Create an equal-winding outline and hit both sides of the square.
5. Cull negative winding and observe one remaining triangle. Release all owned outputs.

```text
triangles 2
second area -100
uvt 0.190476 0.571429 2.100000
union 1 1
culled 1
```

## API

| API | Purpose |
|---|---|
| [fvm_graphics_mesh_build, count, get, destroy](../../../doc/FVM_GRAPHICS_MESH_BUILD.md) | Validate, copy, inspect and free triangles. |
| [fvm_graphics_mesh_sample](../../../doc/FVM_GRAPHICS_MESH_SAMPLE.md) | Barycentric coverage and UVT. |
| [fvm_graphics_mesh_outline](../../../doc/FVM_GRAPHICS_MESH_OUTLINE.md) | Solid union contour. |
| [fvm_path_hit_test, fvm_path_destroy](../../../include/flashvm/path.h) | Query and release a path. |

No context, graphics device, AS3 method or Stage3D playback is required.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:62](../../../include/flashvm/graphics_mesh.h#L62) |
| `fvm_graphics_mesh_outline` | function | [include/flashvm/graphics_mesh.h:84](../../../include/flashvm/graphics_mesh.h#L84) |
| `fvm_graphics_mesh_sample` | function | [include/flashvm/graphics_mesh.h:77](../../../include/flashvm/graphics_mesh.h#L77) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../../../include/flashvm/path.h#L64) |
| `fvm_path_hit_test` | function | [include/flashvm/path.h:103](../../../include/flashvm/path.h#L103) |
<!-- source-links:end -->
