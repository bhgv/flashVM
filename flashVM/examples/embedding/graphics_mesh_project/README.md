# C89 tutorial: projected UVT mesh

[Русский](README.ru.md) · [main.c](main.c) · [API](../../../doc/FVM_GRAPHICS_MESH_PROJECT_DEVICE.md)

From the flashVM component directory:

```sh
cmake -S . -B build-mesh -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-mesh --target flashvm_examples_embedding_graphics_mesh_project_main
ctest --test-dir build-mesh -R '^flashvm_examples_embedding_graphics_mesh_project_main$' -V
```

1. Build a local triangle with three UVT triples. Source weights are 1, 2, 1.
2. With depth z=x, focal length 100, local (25,25) projects to stage (20,20). Apply the host affine to get (38,32).
3. Clip to the provided device viewport. Search the output fan for this point and check UV=(0.40,0.20). The local weights before UVT are (0.50,0.25,0.25); after multiplying by T, normalize by 1.25.
4. Destroy both independently owned meshes.

Expected output: `projected UV 0.40 0.20`.

| API | Purpose |
|---|---|
| [fvm_graphics_mesh_build and destroy](../../../doc/FVM_GRAPHICS_MESH_BUILD.md) | Local copied geometry and ownership. |
| [fvm_graphics_mesh_project_device](../../../doc/FVM_GRAPHICS_MESH_PROJECT_DEVICE.md) | Projection, clipping and depth composition. |
| [fvm_graphics_mesh_sample](../../../doc/FVM_GRAPHICS_MESH_SAMPLE.md) | Query interpolated texture coordinates. |

No graphics backend, interpreter or JIT is needed for the computation.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:66](../../../include/flashvm/graphics_mesh.h#L66) |
| `fvm_graphics_mesh_project_device` | function | [include/flashvm/graphics_mesh.h:121](../../../include/flashvm/graphics_mesh.h#L121) |
| `fvm_graphics_mesh_sample` | function | [include/flashvm/graphics_mesh.h:81](../../../include/flashvm/graphics_mesh.h#L81) |
<!-- source-links:end -->
