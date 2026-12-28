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

Third event: configure D24S8, set EQUAL stencil comparison, increment on pass, invert on depth failure, zero on stencil failure. Draw far red and near green with reference 17 then 18, reject an invalid action and partially invalid batch atomically. Clear S8 to 91 independently; a depth-failed red triangle inverts the first byte to 164. The runner checks green at (0,0), blue elsewhere, and exact D24S8 bytes 00 00 40 a4 at (0,0); remaining samples keep depth 1 and stencil 91. [Stencil methods](../../../doc/AVM2_CONTEXT3D_STENCIL.md).
[Depth methods](../../../doc/AVM2_CONTEXT3D_DEPTH.md) · [C90 depth example](../../embedding/graphics_depth/README.md).

Fourth and fifth events: upload one BitmapData texel, select fs7 through [setTextureAt](../../../doc/AVM2_CONTEXT3D_SET_TEXTURE_AT.md), select tex AGAL, reject disposed texture and out-of-range slot. The runner checks RGBA (23,69,103,255) at (0,0) on both presents, with an explicit GC between and only a Context3D root. Null unbinds; a rejected draw preserves the earlier successful triangle. Source-built ASC acceptance remains pending when the compiler is unavailable.
