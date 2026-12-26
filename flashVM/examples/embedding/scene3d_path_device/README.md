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
