# AS3 tutorial: projected bounds

[Русский](README.ru.md) · [SpatialBoundsTutorial.as](SpatialBoundsTutorial.as) · [Reference](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md)

## Walkthrough

1. Draw a 100×100 square on a clip at (220,270).
2. Set depth 250, focal 250 and center (100,150): the Stage width halves.
3. Compare getRect(stage) with getRect(panel) and use hitTestPoint with false.
4. Restore the affine matrix.

## Build and run

From repository root: CMake, Ninja, C/C++ toolchains, Java, Python 3 and Git. ASC is compile-time only.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_timeline
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_spatial_bounds/SpatialBoundsTutorial.as
```

## Expected trace

```text
flat 220 270 100 100
stage 160 210 50 50
local 0 0 100 100
bounds-hit true false
reset 220 270 100 100
```

Runner checks both ASC settings, interpreter and JIT.

## API

| API | Purpose |
|---|---|
| [getRect, hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md) | Projected bounds. |
| [z](../../../doc/AVM2_DISPLAYOBJECT_Z.md) | Depth. |
| [Transform.perspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) | Camera. |
| [Transform.matrix](../../../doc/AVM2_TRANSFORM_MATRIX.md) | Clear spatial pose. |

[C89 tutorial](../../embedding/scene3d_bounds/README.md)
