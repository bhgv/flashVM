# First Stage3D software frame

[Русский](README.ru.md) · [Stage3D contract](../../../doc/AVM2_STAGE3D.md) · [Native device](../../../doc/GRAPHICS_DEVICE.md)

The [document class](Stage3DMovie.as) requests a real software Context3D and
runs through its full initial lifecycle without any GPU or OS window. It keeps
a previous context so we can detect whether recreation wrongly revives it.


[AS3 geometry buffers](../../../doc/AVM2_STAGE3D_BUFFERS.md). The example also checks native buffer bytes, rejected uploads, GC and stale tokens after disposal.
[AS3 textures](../../../doc/AVM2_STAGE3D_TEXTURES.md) adds separate mip and cube-face checks.

## Build and run

From the repository root, using CMake 3.10, Ninja, Java, Python 3 and the
[pinned independent ASC SDK](../../../tests/fixtures/avm2/swf10/prepare_asc.py):

```sh
ROOT="$PWD"
ASC_DIR="$ROOT/flashVM/tests/fixtures/avm2/swf10"
RUFFLE=$(PYTHONPATH="$ASC_DIR" python3 -c 'from prepare_asc import prepare; print(prepare(None))')
mkdir -p build-stage3d
cd build-stage3d
cmake -G Ninja "$ROOT/flashVM" \
  -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF \
  -DFVM_BUILD_TESTS=ON -DFVM_RUFFLE_ASC_ROOT="$RUFFLE"
cmake --build . --target flashvm_tests_avm2_stage3d
ctest -V -R '^flashvm_tests_avm2_stage3d$'
```

No generated SWF or ABC is stored in Git. The runner compiles the source in
temporary directories in both ASC optimization modes and checks the actual
movie and C host snapshots.

## Walkthrough

- Get the fixed vector of plane handles; consecutive reads give the same plane.
  Save placement, visibility and register the creation callback.
- Request software. The constructor returns with context3D still null. The host
  performs its owner render boundary; only then does the first event arrive.
- Configure 4 × 3 pixels, no depth/stencil or multisampling. Clear red, present,
  then clear green without presenting. The host sees all 12 red pixels. Out-of-range components clamp; a rejected MSAA reconfiguration leaves the original buffer intact.
- Create 2D and cube textures from Context3D, upload 2 × 2 BitmapData and one BGRA pixel from ByteArray offset 1. Mutate the sources; the native bytes must survive. Accept the BGRA optimization hint without changing storage, dispose the temporary target, and verify eight rejections, zero-filled untouched faces and GC of a temporary texture.
- On the next event, the same Context3D presents green. Dispose with recreation
  on the third event; host info and readback report NOT_FOUND. The fourth event
  contains a different object, renders blue; the old object's driverInfo is
  still Disposed, and present on it raises a guest exception. On the fifth, dispose without recreation.
- The [expected trace](Stage3DMovie.trace.txt) records each transition. The
  [host runner](../../../tests/avm2_stage3d.cpp) checks pixel colors, presentation
  serials, GC between callbacks, movie replacement and historical admission.

For real embedding, call [fvm_stage_prepare_render](../../../doc/FVM_STAGE_PREPARE_RENDER.md)
outside guest execution, then [info](../../../doc/FVM_STAGE3D_INFO.md) and
[readback](../../../doc/FVM_STAGE3D_READBACK.md). Do not use the example as a
claim of GPU acceleration: MSAA and GPU execution still require later stages; [CPU layer composition](../../../doc/FVM_STAGE3D_COMPOSITE.md) is available;
software [AGAL triangles and depth](../swf13_stage3d_draw/README.md) are separate.

## Program3D

Generate MOV from AGAL1 fields without a binary asset, upload through a bound method, check position/endian, mutate ByteArray, reject unsupported tex and null, collect a temporary resource, and test a stale program after recreation. The C test evaluates both actual uploaded plans. [API](../../../doc/AVM2_STAGE3D_PROGRAMS.md). No drawTriangles.

## Selection and constants

The constants method fills vc0–1, fc0 and fc27 with [program selection](../../../doc/AVM2_CONTEXT3D_SET_PROGRAM.md), [Vector](../../../doc/AVM2_CONTEXT3D_SET_CONSTANTS_VECTOR.md) upload using explicit/default counts, and [Matrix](../../../doc/AVM2_CONTEXT3D_SET_CONSTANTS_MATRIX.md) upload in both orders. Mutating the original data must leave the native snapshot intact. Invalid ranges, type and nonfinite value reject without partial writes. A selected temporary program has no ordinary AS3 reference and must survive GC via the context; changing selection lets GC release it. The recreated context rejects the old program, and explicit disposal of a selected program unbinds it. The host checks C API execution, both output registers and matrix banks, not only trace. ByteArray constants, vertex binding and drawing remain later work.
## Vertex attribute binding

[setVertexBufferAt](../../../doc/AVM2_CONTEXT3D_SET_VERTEX_BUFFER.md) binds three views of one buffer and a temporary buffer at slot 7, retained only by Context3D. The runner inspects native attributes after GC, failed ranges and formats, disposal of all matching slots, release after null, and rejection of the old foreign buffer. No drawing yet.

## Host context loss

An extra scenario in the same runner uses the [host loss C API](../../../doc/FVM_STAGE3D_LOSE.md) after the green frame while guest references to program, texture and geometry are still live. Immediately after loss host info/readback must report no device; the new context has not yet been created. Repeating the notice must not add another event. At a later render the creation event gets a new wrapper; the existing dispose/recreate and stale-resource checks verify that the original objects never revive. After the blue frame and stop there are no extra events. Stage3D host context loss reports interpreter/JIT and fallback statistics. This is a software loss model, not physical GPU evidence.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:118](../../../include/flashvm/stage.h#L118) |
<!-- source-links:end -->
