# C89 tutorial: projecting a filled path

[Русский](README.ru.md) · [main.c](main.c) · [Reference](../../../doc/FVM_SCENE3D_PROJECT_FILL_PATH.md)

## Build and run

From the flashVM component directory:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_path_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_path_main$' -V
```

## Walkthrough

1. Create a local open rectangular contour crossing the eye at x=0.
2. Set a matrix with depth x and Stage coordinates 1+2/x and y/x, threshold 0.5 and viewport [0,-1]–[3,1].
3. Obtain a new path (six vertices and CLOSE). Verify bounds and point (2,0).
4. Destroy both paths. The returned path can be passed to the existing fill API with the original fill rule.

## Expected output

```text
vertices 6
stage 1.500 -1.000 3.000 1.000
hit 1
```

## API

| API | Purpose |
|---|---|
| [fvm_scene3d_project_fill_path](../../../doc/FVM_SCENE3D_PROJECT_FILL_PATH.md) | Bounded projection and clipping. |
| [fvm_path_create, fvm_path_add, fvm_path_count](../../../include/flashvm/path.h) | Create and populate a path. |
| [fvm_path_bounds, fvm_path_hit_test, fvm_path_destroy](../../../include/flashvm/path.h) | Bounds, hit and cleanup. |

No VM context or graphics device. Curves can be added via QUADRATIC/CUBIC (see [test](../../../tests/avm2_scene3d_path.cpp)); this API does not handle strokes or textures.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_path_add` | function | [include/flashvm/path.h:68](../../../include/flashvm/path.h#L68) |
| `fvm_path_bounds` | function | [include/flashvm/path.h:97](../../../include/flashvm/path.h#L97) |
| `fvm_path_count` | function | [include/flashvm/path.h:72](../../../include/flashvm/path.h#L72) |
| `fvm_path_create` | function | [include/flashvm/path.h:60](../../../include/flashvm/path.h#L60) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../../../include/flashvm/path.h#L64) |
| `fvm_path_hit_test` | function | [include/flashvm/path.h:103](../../../include/flashvm/path.h#L103) |
| `fvm_scene3d_project_fill_path` | function | [include/flashvm/scene3d.h:565](../../../include/flashvm/scene3d.h#L565) |
<!-- source-links:end -->
