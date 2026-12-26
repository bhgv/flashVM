# AS3 tutorial: indexed triangles and culling

[Русский](README.ru.md) · [Source](GraphicsTrianglesTutorial.as) · [API](../../../doc/AVM2_GRAPHICS_DRAWTRIANGLES.md)

## Walkthrough

1. Define four corners and six indices: the first triangle has positive area in y-down coordinates; the second has negative area.
2. Place two shapes 100 pixels apart. Draw both orientations in the first; in the second cull positive orientation.
3. Mutate the input vectors. Retained geometry must not change.
4. Probe the two triangle interiors on each shape. Both points hit on the first; only the second point hits on the right.

## Build and run

From repository root, with CMake, Ninja, C/C++ toolchain, Git, Java and Python 3. Reuse an existing ruffle-asc checkout at the pinned revision if available.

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
  flashVM/examples/actionscript/swf10_graphics_triangles/GraphicsTrianglesTutorial.as
```

## Expected trace

```text
both true true
culled false true
```


The runner checks both ASC compiler settings and the interpreter and JIT.

## API

| API | Purpose |
|---|---|
| [Graphics.drawTriangles](../../../doc/AVM2_GRAPHICS_DRAWTRIANGLES.md) | Draw indexed faces, choose orientation culling. |
| [Graphics.beginFill, endFill](../../../src/avm2/graphics.cpp) | Current retained solid fill. |
| [Shape.hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) | Query retained mesh silhouette. |
| [Vector](../swf10_typed_data/README.md) | Typed numeric and index inputs. |

[C mesh tutorial](../../embedding/graphics_mesh/README.md) · [C version of UV raster tutorial](../../embedding/graphics_mesh_draw/README.md) · [UV/UVT and live bitmap fixture](../../../tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as)
