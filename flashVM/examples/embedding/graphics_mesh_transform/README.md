# C89 tutorial: affine mesh copy

[Русский](README.ru.md) · [main.c](main.c) · [API](../../../doc/FVM_GRAPHICS_MESH_COPY_AFFINE.md)

## Build and run

From the flashVM component directory:

```sh
cmake -S . -B build-mesh -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-mesh --target flashvm_examples_embedding_graphics_mesh_transform_main
ctest --test-dir build-mesh -R '^flashvm_examples_embedding_graphics_mesh_transform_main$' -V
```

## Walkthrough

1. Build one clockwise local triangle; negative culling keeps it.
2. Reflect x and translate using x' = 6 − x, y' = y + 1. The copied area changes from +16 to −16; the triangle remains present because culling is not reapplied.
3. At (5,2), the local position was (1,1), hence UV=(0.25,0.25).
4. Destroy both independently owned meshes.

```text
mirrored area -16
sample 0.25 0.25
```

| API | Purpose |
|---|---|
| [fvm_graphics_mesh_build, get, destroy](../../../doc/FVM_GRAPHICS_MESH_BUILD.md) | Validate and inspect copied triangles. |
| [fvm_graphics_mesh_copy_affine](../../../doc/FVM_GRAPHICS_MESH_COPY_AFFINE.md) | Affine snapshot, preserve UVT and indices. |
| [fvm_graphics_mesh_sample](../../../doc/FVM_GRAPHICS_MESH_SAMPLE.md) | Query unchanged texture coordinates. |

Works without graphics, interpreter or JIT.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:64](../../../include/flashvm/graphics_mesh.h#L64) |
| `fvm_graphics_mesh_copy_affine` | function | [include/flashvm/graphics_mesh.h:106](../../../include/flashvm/graphics_mesh.h#L106) |
| `fvm_graphics_mesh_sample` | function | [include/flashvm/graphics_mesh.h:79](../../../include/flashvm/graphics_mesh.h#L79) |
<!-- source-links:end -->
