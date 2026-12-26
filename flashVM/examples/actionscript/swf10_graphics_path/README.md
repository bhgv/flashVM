# AS3 tutorial: winding in Graphics.drawPath

[Русский](README.ru.md) · [GraphicsPathTutorial.as](GraphicsPathTutorial.as) · [API reference](../../../doc/AVM2_GRAPHICS_DRAWPATH.md)

## Walkthrough

1. Define ten commands and twenty coordinates forming two clockwise nested rectangles.
2. Create two Shape objects, offset the right one by 120 pixels.
3. Begin a solid fill on both, pass the same typed vectors to drawPath, change only winding, then end the fill.
4. Query an outer and center point of each. The left has a hole; the right center is filled.

## Build and run

From repository root: CMake, Ninja, C/C++ toolchain, Java, Python 3 and Git. ASC imports are compile-time only. If ruffle-asc is already at the pinned revision, reuse it.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_graphics_path/GraphicsPathTutorial.as
```

## Expected trace

```text
evenOdd true false
nonZero true true
```

The runner checks both ASC compiler settings and the interpreter and JIT separately.

## API

| API | Purpose |
|---|---|
| [Graphics.drawPath](../../../doc/AVM2_GRAPHICS_DRAWPATH.md) | Decode typed commands with evenOdd or nonZero fill. |
| [Graphics.beginFill, endFill](../../../src/avm2/graphics.cpp) | Current retained solid fill. |
| [Shape.hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) | Precise geometry query. |
| [Vector](../../../doc/AVM2_SWF10_GEOMETRY.md) | Typed inputs; see the [typed data tutorial](../swf10_typed_data/README.md). |

[C89 tutorial with equivalent inputs](../../embedding/graphics_path/README.md).
