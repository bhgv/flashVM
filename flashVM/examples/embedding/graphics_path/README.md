# C89 tutorial: retained graphics path

[Русский](README.ru.md) · [main.c](main.c) · [Numeric API](../../../doc/FVM_GRAPHICS_PATH_BUILD.md) · [Clip API](../../../doc/FVM_GRAPHICS_CLIP_DRAW_PATH.md)

## Build and run

From the flashVM component directory (C/C++ toolchain and CMake):

```sh
cmake -S . -B build-graphics -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-graphics --target flashvm_examples_embedding_graphics_path_main
ctest --test-dir build-graphics -R '^flashvm_examples_embedding_graphics_path_main$' -V
```

## Walkthrough

1. Build two nested, equally oriented rectangles with ten command selectors and twenty coordinates. Numeric decoding does not need a context.
2. Create a runtime and context, install standard native types and root two MovieClips. Apply beginFill to both.
3. Copy the native path into the first clip with evenOdd; decode and append the same arrays directly to the second with nonZero.
4. Destroy the original path, collect managed garbage and verify inside/center points.
5. Reject a malformed tail and foreign context; an empty stream also preserves the first clip.
6. Clear the clips and compare a cubic curve through the command stream and the native pen.

```text
commands 10
evenOdd 1 0
nonZero 1 1
preserved 1
cubic 1 0 1 0
```

## API

| API | Purpose |
|---|---|
| [fvm_graphics_path_build](../../../doc/FVM_GRAPHICS_PATH_BUILD.md) | Decode into an owned path. |
| [fvm_graphics_clip_append_path, fvm_graphics_clip_draw_path](../../../doc/FVM_GRAPHICS_CLIP_DRAW_PATH.md) | Copy or decode and publish retained path with winding. |
| [fvm_scene3d_clip_hit_shape](../../../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.md) | Test precise geometry. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h) | Create native drawing clip. |
| [fvm_gc_pin, fvm_gc_collect](../../../include/flashvm/gc.h) | Keep managed clips alive, collect garbage. |
| [fvm_path_count, fvm_path_destroy](../../../include/flashvm/path.h) | Inspect and release numerical path. |

No script or graphics device required. The context owns all retained drawing state. [Corresponding AS3 lesson](../../actionscript/swf10_graphics_path/README.md).
