# AS3 indexed triangle without a GPU (SWF13)

[Русский](README.ru.md) · [Source](Stage3DDrawMovie.as) ·
[drawTriangles](../../../doc/AVM2_CONTEXT3D_DRAW_TRIANGLES.md) ·
[C90 equivalent](../../embedding/graphics_draw/README.md)

The original movie creates a 2x2 backbuffer, generates two MOV AGAL1 shaders,
uploads three clip positions and an index buffer. First it draws a red
triangle over blue; an invalid second triangle in the next submission
must roll back even the valid first triangle. After explicit present and GC,
the second event draws a cyan triangle from index offset 3 with the default
remaining count. It rejects a disposed buffer.

The [native runner](../../../tests/avm2_stage3d_draw.cpp) reads the actual
front RGBA8 surfaces after each event; pixel (0,0) is red then cyan,
and the other three stay blue. It requires real JIT entries with zero fallback
for admitted profiles, not just trace text.

Build following the [source ASC runner](../swf13_stage3d/README.md), setting
FVM_RUFFLE_ASC_ROOT to the prepared pinned ASC tree. With CMake 3.10 configured,
from its build directory run:

```sh
cmake --build . --target flashvm_tests_avm2_stage3d_draw
ctest -V -R '^flashvm_tests_avm2_stage3d_draw$'
```

Both compiler optimization settings, SWF12/13, seven API profiles,
interpreter and JIT are tested. Expected trace is
[Stage3DDrawMovie.trace.txt](Stage3DDrawMovie.trace.txt).
No SWF binary in the repository; without ASC the test is explicitly skipped.

[Pipeline edits](../../../doc/AVM2_CONTEXT3D_PIPELINE.md):
all-face cull and empty scissor draw nothing; additive blending and the G/B mask turn yellow over blue into cyan. An invalid factor is rejected without disturbing the accepted pair. Reconfiguration restores replacement.

Third event: configure D24S8, draw far red and near green, reject a partially
invalid batch atomically, occlude later red, then clear stencil only to 91.
The runner checks green at (0,0), blue elsewhere, and exact D24S8 bytes
00 00 40 5b at (0,0); the remaining samples keep depth 1 and stencil 91.
[Depth methods](../../../doc/AVM2_CONTEXT3D_DEPTH.md) · [C90 depth example](../../embedding/graphics_depth/README.md).

Fourth event: front-face masked SET, transaction rollback, depth-fail increment,
and second admitted draw. The pixel remains green with exact D24S8 00 00 40 a7;
other samples keep depth 1 and stencil 75 (hex). [Stencil API](../../../doc/AVM2_CONTEXT3D_STENCIL.md).

Fifth event: half-opacity red over blue, invalid draw rollback and rejected factor pair, then green with only G writable. Runner checks RGBA 128,128,128,191; other pixels remain blue. [Blend C API](../../../doc/FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.md).
