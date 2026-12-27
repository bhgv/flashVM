# Upload Stage3D geometry

[Русский](README.ru.md) · [API](../../../doc/AVM2_STAGE3D_BUFFERS.md) · [Native buffer tutorial](../../embedding/graphics_buffers/README.md)

The [document class](Stage3DBuffers.as) loads a triangle's data into actual CPU device storage. There is deliberately no draw call until shader and pipeline implementation.

## Build and run

From the repository root with CMake 3.10, Ninja, Java, Python 3 and the pinned ASC SDK:

```sh
ROOT="$PWD"
ASC_DIR="$ROOT/flashVM/tests/fixtures/avm2/swf10"
RUFFLE=$(PYTHONPATH="$ASC_DIR" python3 -c 'from prepare_asc import prepare; print(prepare(None))')
mkdir -p build-stage3d-buffers
cd build-stage3d-buffers
cmake -G Ninja "$ROOT/flashVM" \
  -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF \
  -DFVM_BUILD_TESTS=ON -DFVM_RUFFLE_ASC_ROOT="$RUFFLE"
cmake --build . --target flashvm_tests_avm2_stage3d_buffers
ctest -V -R '^flashvm_tests_avm2_stage3d_buffers$'
```

SWF and ABC are generated in build/temporary directories only.

## Walkthrough

1. After CONTEXT3D_CREATE, configure a 4 × 3 color buffer, allocate three two-component vertices and three indices. Each vertex is eight bytes; each index two.
2. Upload from typed vectors, then replace a vertex and an index from separate ByteArrays with explicit source offsets. Check that the ByteArray cursor does not move.
3. Invalid destination ranges and short inputs must raise RangeError before changes. Native host reports three buffers (including a temporary one), 142 logical bytes.
4. Dispose one buffer twice, drop the temporary reference, and let the host collect. The host now sees one buffer and 120 bytes, including the two 4 × 3 RGBA8 surfaces.
5. Dispose the context with recreation. Old references cannot upload, even after the allocator supplies a new device. Disposal of older buffers cannot damage replacement storage.
6. Dispose the last context without recreation. The [expected trace](Stage3DBuffers.trace.txt) and [host regression](../../../tests/avm2_stage3d_buffers.cpp) check both engines and the FP11.0 admission gate.

No shaders, vertex attribute bindings or drawing are included. The bytes are owned by the shared C graphics API; this is not a GPU performance benchmark.
