# C89 tutorial: textured triangle raster

[Русский](README.ru.md) · [main.c](main.c) · [Draw API](../../../doc/FVM_GRAPHICS_MESH_DRAW.md)

## Build and run

From the flashVM component directory:

```sh
cmake -S . -B build-mesh -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-mesh --target flashvm_examples_embedding_graphics_mesh_draw_main
ctest --test-dir build-mesh -R '^flashvm_examples_embedding_graphics_mesh_draw_main$' -V
```

## Walkthrough

1. Build an indexed 4×4 quad with normalized UV and both triangle orientations.
2. Initialize the bitmap paint, attach a 2×2 RGBA texture and select edge extension.
3. Draw with a 32-candidate work budget. Check that each of the four 2×2 destination quadrants matches one source texel, including the shared diagonal.
4. Repeat with budget 31. The call fails before drawing; compare the entire active surface.
5. Release the mesh; the texture and destination remain caller-owned.

```text
quad red green blue yellow
budget 31 preserves 16 pixels
```

## API

| API | Purpose |
|---|---|
| [fvm_graphics_mesh_build, destroy](../../../doc/FVM_GRAPHICS_MESH_BUILD.md) | Validate, copy and free geometry. |
| [fvm_bitmap_paint_init](../../../include/flashvm/bitmap_paint.h#L23) | Initialize borrowed texture parameters. |
| [fvm_graphics_mesh_draw](../../../doc/FVM_GRAPHICS_MESH_DRAW.md) | Device-space textured raster, bounded transaction. |

Requires a graphics profile. This is a C ABI tutorial, not an AS3 drawTriangles or Stage3D example.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_bitmap_paint_init` | function | [include/flashvm/bitmap_paint.h:23](../../../include/flashvm/bitmap_paint.h#L23) |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:66](../../../include/flashvm/graphics_mesh.h#L66) |
| `fvm_graphics_mesh_draw` | function | [include/flashvm/graphics_mesh.h:98](../../../include/flashvm/graphics_mesh.h#L98) |
<!-- source-links:end -->
