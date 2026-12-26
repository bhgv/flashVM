# C89 tutorial: clipping before perspective division

[Русский](README.ru.md) · [main.c](main.c) · [Reference](../../../doc/FVM_SCENE3D_CLIP_RECT.md)

## Build and run

From the flashVM component directory:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_clip_rect_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_clip_rect_main$' -V
```

## Walkthrough

1. Set a matrix with depth equal to local x and Stage coordinates 1+2/x and y/x. The rectangle crosses the eye at x=0.
2. Choose near_depth=0.5 and viewport [0,-1]–[3,1]. Clipping yields six vertices.
3. Compute the min/max Stage coordinates of six vertices and verify numerically.

## Expected output

```text
vertices 6
stage 1.500 -1.000 3.000 1.000
```

## API

| API | Purpose |
|---|---|
| [fvm_scene3d_clip_rect](../../../doc/FVM_SCENE3D_CLIP_RECT.md) | Five-half-plane clipping. |
| [FVM_Scene3DMatrix, FVM_Scene3DCamera, FVM_Scene3DClippedRect](../../../include/flashvm/scene3d.h) | Input matrix, camera, local/Stage polygon. |

No VM context, device or allocation. The tutorial demonstrates geometry, not completed raster output.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_scene3d_clip_rect` | function | [include/flashvm/scene3d.h:511](../../../include/flashvm/scene3d.h#L511) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../../../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DClippedRect` | struct | [include/flashvm/scene3d.h:492](../../../include/flashvm/scene3d.h#L492) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../../../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
