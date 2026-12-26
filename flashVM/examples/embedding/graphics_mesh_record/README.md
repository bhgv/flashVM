# C++98 tutorial: detached mesh replay

[Русский](README.ru.md) · [main.cpp](main.cpp) · [Internal renderer C entry](../../../doc/FVM_MOVIE_RASTER_MESH.md)

## Build and run

From the flashVM component directory:

```sh
cmake -S . -B build-mesh -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-mesh --target flashvm_examples_embedding_graphics_mesh_record_main
ctest --test-dir build-mesh -R '^flashvm_examples_embedding_graphics_mesh_record_main$' -V
```

## Walkthrough

1. Create a 4×4 detached native recording and an indexed quad with UV coordinates.
2. Attach a red/green 2×1 texture and record the mesh using the copied-command budget.
3. Destroy the original mesh and erase the original texture pixels.
4. Replay the recording into the destination. Check all 16 pixels against the red left half and green right half.
5. Destroy the recording, releasing its independent copies.

```text
detached red green after source release
```

| API | Purpose |
|---|---|
| [fvm_graphics_mesh_build, destroy](../../../doc/FVM_GRAPHICS_MESH_BUILD.md) | Own author geometry. |
| [fvm_movie_raster_mesh](../../../doc/FVM_MOVIE_RASTER_MESH.md) | Snapshot geometry and texture. |
| [fvm_movie_raster_create, draw, destroy](../../../src/render/movie_raster.hpp) | Internal detached recording lifecycle. |

Uses internal renderer headers and a graphics profile. This is the same detached recording used by the native movie renderer, not a full AS3 drawTriangles example.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:66](../../../include/flashvm/graphics_mesh.h#L66) |
| `fvm_movie_raster_create` | function | [src/render/movie_raster.cpp:147](../../../src/render/movie_raster.cpp#L147) |
| `fvm_movie_raster_mesh` | function | [src/render/movie_raster.cpp:287](../../../src/render/movie_raster.cpp#L287) |
<!-- source-links:end -->
