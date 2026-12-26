# C89 tutorial: retained indexed triangles

[Русский](README.ru.md) · [main.c](main.c) · [Numeric API](../../../doc/FVM_GRAPHICS_MESH_BUILD.md) · [Clip API](../../../doc/FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.md)

## Build and run

From the flashVM component directory (C/C++ toolchain and CMake):

```sh
cmake -S . -B build-graphics -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-graphics --target flashvm_examples_embedding_graphics_triangles_main
ctest --test-dir build-graphics -R '^flashvm_examples_embedding_graphics_triangles_main$' -V
```

## Walkthrough

1. Build two indexed triangles with opposite winding in an independent native mesh.
2. Install standard native types; create and pin two MovieClips. Apply beginFill to both.
3. Append the mesh to the first clip. Decode the same numeric arrays directly into the second with positive culling.
4. Reject a foreign context, invalid index and SWF 9; empty indices draw nothing.
5. Destroy the native mesh, change input arrays, collect GC and compare the two interior points.

```text
both 1 1
culled 0 1
preserved 1
```

## API

| API | Purpose |
|---|---|
| [fvm_graphics_mesh_build, fvm_graphics_mesh_destroy](../../../doc/FVM_GRAPHICS_MESH_BUILD.md) | Create and release an independent numerical mesh. |
| [fvm_graphics_clip_append_mesh, fvm_graphics_clip_draw_triangles](../../../doc/FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.md) | Copy or decode and publish triangles. |
| [fvm_scene3d_clip_hit_shape](../../../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.md) | Test precise retained geometry. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h#L121) | Create a native clip. |
| [fvm_gc_pin, fvm_gc_collect](../../../include/flashvm/gc.h) | Root managed objects and collect garbage. |

No script or graphics device required. [Equivalent AS3 tutorial](../../actionscript/swf10_graphics_triangles/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_gc_collect` | function | [include/flashvm/gc.h:54](../../../include/flashvm/gc.h#L54) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_graphics_clip_append_mesh` | function | [include/flashvm/graphics_mesh.h:113](../../../include/flashvm/graphics_mesh.h#L113) |
| `fvm_graphics_clip_draw_triangles` | function | [include/flashvm/graphics_mesh.h:118](../../../include/flashvm/graphics_mesh.h#L118) |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:64](../../../include/flashvm/graphics_mesh.h#L64) |
| `fvm_graphics_mesh_destroy` | function | [include/flashvm/graphics_mesh.h:70](../../../include/flashvm/graphics_mesh.h#L70) |
| `fvm_movieclip_create` | function | [include/flashvm/movieclip.h:121](../../../include/flashvm/movieclip.h#L121) |
| `fvm_scene3d_clip_hit_shape` | function | [include/flashvm/scene3d.h:445](../../../include/flashvm/scene3d.h#L445) |
<!-- source-links:end -->
