# C89 tutorial: projected paths in host coordinates

[Русский](README.ru.md) · [main.c](main.c) · [Reference](../../../doc/FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md)

## Build and run

From the flashVM component directory:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_path_device_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_path_device_main$' -V
```

## Walkthrough

1. Create the local contour from the [projection tutorial](../scene3d_path/README.md).
2. Set the device transform x'=2*x+7, y'=3*y+11; transform viewport to [7,8]–[13,14].
3. Compute the clipped path and verify hit (11,11) without altering the source.
4. Destroy both paths.

```text
vertices 6
device 10.000 8.000 13.000 14.000
hit 1
```

## API

| API | Purpose |
|---|---|
| [fvm_scene3d_project_fill_path_device](../../../doc/FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md) | Perspective and host affine with device-space clipping. |
| [fvm_path_create, fvm_path_add, fvm_path_count](../../../include/flashvm/path.h) | Path and commands. |
| [fvm_path_bounds, fvm_path_hit_test, fvm_path_destroy](../../../include/flashvm/path.h) | Bounds, hit and cleanup. |

No VM, device or AS3 camera mutation.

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
| `fvm_scene3d_project_fill_path_device` | function | [include/flashvm/scene3d.h:580](../../../include/flashvm/scene3d.h#L580) |
<!-- source-links:end -->
