# AS3 tutorial: projected shape hit queries

[Русский](README.ru.md) · [SpatialHitTutorial.as](SpatialHitTutorial.as) · [Reference](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.md)

## Walkthrough

1. Create a MovieClip and fill a local 100×100 rectangle at (220,270). Test Stage points (180,230) and (240,300).
2. Set z=250 and a camera with focal 250 and center (100,150). The same points exchange hit and miss.
3. Set scrollRect=(10,20,30,40), test two neighboring points in the projected viewport.
4. Clear scrollRect and assign a 2D Matrix. The original affine test returns.

## Build and run

From repository root, with CMake, Ninja, C/C++ toolchains, Java, Python 3 and Git. ASC and declarations from the pinned Ruffle revision are compile-time only.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_spatial_hit/SpatialHitTutorial.as
```

## Expected trace

```text
flat false true
projected true false
viewport true false
reset true
```

The runner checks ASC with and without optimization, then interpreter and JIT.

## API

| API | Purpose |
|---|---|
| [hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) | Shape query with true. |
| [z](../../../doc/AVM2_DISPLAYOBJECT_Z.md) | Depth. |
| [Transform.perspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) | Camera settings. |
| [Transform.matrix](../../../doc/AVM2_TRANSFORM_MATRIX.md) | Restore affine. |
| [Graphics, scrollRect](../../../src/standard/movieclip.cpp) | Ordinary fill and content viewport. |

The tutorial checks geometry, not a rendered image. See the [C89 tutorial](../../embedding/scene3d_hit/README.md).
