# C89 tutorial: projected Stage bounds

[Русский](README.ru.md) · [main.c](main.c) · [Reference](../../../doc/FVM_SCENE3D_CLIP_STAGE_BOUNDS.md)

## Build and run

From the flashVM component directory:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_bounds_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_bounds_main$' -V
```

## Walkthrough

1. Create a context, install the standard library, create and pin a clip.
2. Draw a local 100×100 square, set affine position (220,270) and camera.
3. Set Z=250; query the shared Stage envelope.
4. Clear the pose, repeat the query, unpin and destroy context/runtime.

## Expected output

```text
projected 160.000 210.000 210.000 260.000
flat 220.000 270.000 320.000 370.000
```

## API

| Function | Purpose |
|---|---|
| [fvm_scene3d_clip_stage_bounds](../../../doc/FVM_SCENE3D_CLIP_STAGE_BOUNDS.md) | Four Stage edges and geometry flag. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.md) | Camera. |
| [fvm_scene3d_clip_set_translation](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.md) | Depth. |
| [fvm_scene3d_clip_set_transform](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSFORM.md) | Clear pose. |
| [fvm_movieclip_create / set_matrix](../../../include/flashvm/movieclip.h) | Creation, affine. |
| [fvm_object_call](../../../include/flashvm/value.h#L184), [fvm_value_number](../../../include/flashvm/value.h#L50) | Drawing method calls. |
| [fvm_gc_pin, fvm_gc_unpin](../../../include/flashvm/gc.h) | Retain clip. |

Owner thread; no graphics device.
