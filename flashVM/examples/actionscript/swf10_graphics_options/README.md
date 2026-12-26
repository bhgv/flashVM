# AS3 tutorial: named Graphics options

[Русский](README.ru.md) · [Source](GraphicsOptionsTutorial.as) · [API](../../../doc/AVM2_SWF10_GRAPHICS_OPTIONS.md)

## Walkthrough

1. Resolve the GraphicsPathCommand token dynamically, verify it matches the direct import.
2. Use named move and line commands and NON_ZERO winding to draw the left-hand triangle.
3. Draw the right-hand triangle with TriangleCulling.NEGATIVE; its area is positive and it survives.
4. Two interior hit tests must succeed.

## Build and run

From repository root, with CMake, Ninja, C and C++ compilers, Git, Java, Python 3; reuse a checkout of the pinned ASC compiler sources if available.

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
  --runner build-r04/flashvm_tests_avm2_timeline \
  flashVM/examples/actionscript/swf10_graphics_options/GraphicsOptionsTutorial.as
```


## Expected trace

```text
same class true
inside true true
```

## API

| API | Purpose |
|---|---|
| [GraphicsPathCommand, GraphicsPathWinding, TriangleCulling](../../../doc/AVM2_SWF10_GRAPHICS_OPTIONS.md) | Named selectors for the native Graphics API. |
| [Graphics.drawPath](../../../doc/AVM2_GRAPHICS_DRAWPATH.md) | Draw a path from typed command and number vectors. |
| [Graphics.drawTriangles](../../../doc/AVM2_GRAPHICS_DRAWTRIANGLES.md) | Draw indexed/unindexed triangles and cull locally. |
| [getDefinitionByName](../../../doc/AVM2_TEXT_REFLECTION.md) | Resolve a visible class token. |
| [Shape.hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) | Check precise geometry. |
