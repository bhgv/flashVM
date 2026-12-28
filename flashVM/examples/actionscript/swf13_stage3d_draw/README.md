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

## Sixth to eighth events: render-to-texture

After configuring the 2×2 backbuffer, create a 2×2 RGBA8 target with the optimization hint. Select it with depth/stencil, demonstrate the first-clear gate, clear red and draw green. Invalid antiAlias, invalid 2D face and a shader that samples its own target must be rejected without losing the target. Return to back, select cube face 5 as another color target, then unbind and sample the earlier 2D target. Disposed textures are rejected. The sixth present is green at pixel (0,0), blue elsewhere.

The seventh event selects a separate 4×4 target and clears depth to 0.75 and stencil to 3, then returns without keeping any guest reference. The runner explicitly collects GC and checks active dimensions and D24S8 bytes FF FF BF 03; front readback remains 2×2. The eighth event draws after GC, returns to back, selects and disposes a temporary target, and presents the earlier green sample. The seventh present must contain green at (0,0). The fixture requires a live native JIT and zero fallback for every admitted JIT case.

[Select method](../../../doc/AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) · [Return method](../../../doc/AVM2_CONTEXT3D_SET_RENDER_TO_BACK_BUFFER.md). This is a scoped software reference, not GPU parity or full historical state retention.

Also in event six, [BitmapData capture](../../../doc/AVM2_CONTEXT3D_DRAW_TO_BITMAP_DATA.md) from the 2×2 render target into 1×1 must be green; null and disposed BitmapData reject. After drawing into back, a 3×3 opaque bitmap capture must preserve original color 0x123456 outside the 2×2 extent. Only then present.

The host also checks [front composition](../../../doc/FVM_STAGE3D_COMPOSITE.md): AS3 changes x/y and visible. The oracle compares unit/double scale, negative x, hiding, padding and while a separate texture target is selected.

## Independent planes and host transparency

The same SWF has a two-plane host scenario. The lower plane queues two events and presents blue; the upper queues two events and presents translucent red at x=1. The host checks round-robin service, separate devices, opaque and source-over exact RGBA pixels, padding and independent readback. It then shrinks to one, restores two, collects GC and verifies stale-call rejection, cancellation and a new green plane. Zero planes preserve the background. The same runner executes this scenario in both engines; the Stage3D multi-plane line reports native/fallback. [C90 host configuration](../../../doc/FVM_STAGE3D_CONFIGURE.md).

## Complete frame: video, Stage3D, HUD

In the two-plane scenario AS3 paints a yellow 1×1 rectangle at (1,1). The host creates a real native NetStream with a deterministic 1×1 green snapshot, placed at (0,0) with extent 3×3. This is not a decoder test; that test is separate. The [common frame C call](../../../doc/FVM_STAGE_RENDER_FRAME.md) draws background, video, blue/red 3D fronts, then the HUD. Compare every pixel of 4×3 and 8×6 with padding, in opaque and source-over modes, plus invalid-matrix rejection. An AGG/Cairo build prints Stage frame video, 3D, HUD and resize engine 1/2: PASS. Repeat the commands above using player-jit.defs for the 2D renderer; a minimal profile without it does not print that line. Physical window, decoder and GPU are outside this test.

## Independent plane loss (R19)

With the native runner and three configured planes, the same AS3 source verifies 16 upper Context3D losses with active RTT/D24S8, unchanged lower front and placement, stale objects and exact live-resource accounting. One plane stays absent. Explicit GC between events and SWF reload; both engines, native JIT without fallback. [C API contract](../../../doc/FVM_STAGE3D_LOSE.md).

