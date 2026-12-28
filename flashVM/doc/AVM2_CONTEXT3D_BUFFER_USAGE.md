# Stage3D geometry buffer usage (FP12 / SWF23)

[Русский](AVM2_CONTEXT3D_BUFFER_USAGE.ru.md) · [Geometry buffers](AVM2_STAGE3D_BUFFERS.md) ·
[Stage3D](AVM2_STAGE3D.md) · [R24](SWF24_SUBSET.md)

FlashVM 0.2776 implements the buffer-usage hint introduced in Player 12.
It describes expected update frequency, not a promise of GPU allocation,
performance or immutable content.

## ActionScript API

```actionscript
ctx.createVertexBuffer(numVertices, data32PerVertex, bufferUsage);
ctx.createIndexBuffer(numIndices, bufferUsage);
```

Signatures:

- `Context3D.createVertexBuffer(numVertices:int, data32PerVertex:int, bufferUsage:String = "staticDraw"):VertexBuffer3D`.
- `Context3D.createIndexBuffer(numIndices:int, bufferUsage:String = "staticDraw"):IndexBuffer3D`.
- `flash.display3D.Context3DBufferUsage.STATIC_DRAW:String = "staticDraw"` — hint for infrequent writes.
- `flash.display3D.Context3DBufferUsage.DYNAMIC_DRAW:String = "dynamicDraw"` — hint for frequent writes.

The two read-only, non-enumerable constants and optional arguments require
FP12/SWF23 or newer **in the executing movie**. Earlier or capped movies
retain the original factory argument counts (2 and 1), including on
borrowed handles and bound factory functions. The optional parameter does
not change minimum arity. Static class references beyond the profile are
rejected at load; reflective name resolution and borrowed constant access
also obey the gate. The class gate is shared with the Coco/R compiler and
IDE catalogue; this is not a claim that the compiler emits every Stage3D call.

## Parameters and errors

Counts, components, range validation, native memory limits and resource
ownership follow the [geometry contract](AVM2_STAGE3D_BUFFERS.md).
The existing call dispatcher roots all values. Coerce the numeric arguments
to int before the optional hint to String, then resolve the live device;
this ordering avoids borrowing a lease across reentrant conversion.
Unknown strings or null fail with ArgumentError 2008 before creation.
Old arity and other wrong argument counts fail with 1063. Read-only writes
raise 1074; writing an unavailable name fails. Existing buffers and
resource counters stay unchanged on admission/allocation failure.
Some hidden reads can still report a native missing/unsupported status
instead of historical exceptions.

Omission selects staticDraw. Both values permit repeated upload, including
partial Vector and ByteArray updates, and are subject to identical lifetime,
GC and byte/work budgets. The immutable hint is kept in the common native
token record; its storage expires with the buffer or context generation.
Existing ABI-v1 providers still receive the same byte allocation callback.
The CPU reference does not differentiate the physical memory strategy;
an optional hardware-provider usage callback remains follow-up work.

## Example

```actionscript
import flash.display3D.Context3DBufferUsage;
import flash.display3D.VertexBuffer3D;
import flash.display3D.IndexBuffer3D;

var vertices:VertexBuffer3D =
    ctx.createVertexBuffer(3, 2, Context3DBufferUsage.DYNAMIC_DRAW);
var indices:IndexBuffer3D =
    ctx.createIndexBuffer(3, Context3DBufferUsage.STATIC_DRAW);
vertices.uploadFromVector(new <Number>[0,0,1,0,0,1], 0, 3);
indices.uploadFromVector(new <uint>[0,1,2], 0, 3);
vertices.uploadFromVector(new <Number>[0.5,0], 0, 1);
vertices.dispose();
indices.dispose();
```

Requires a live Context3D and FP12+. Both buffers hold actual geometry;
the example does not issue a draw or rely on hardware optimization.

## Verification

[Guest ABC regression](../tests/avm2_stage3d_buffer_usage.cpp) checks
48 combinations of SWF22–24, four API ceilings, both root orders, and
interpreter/native JIT. It checks symbolic and reflective admission, trait
reflection, read-only writes, default/explicit hints, old bound-call rejection,
actual binary32/uint16 uploads and repeated mutation, traced GC, and disposal.
The [native fixture](../tests/graphics_buffer_typed_fixture.inc) tests
common metadata, provider failure, foreign/stale/raw tokens, memory budget and
callback isolation. [Compiler target regression](../../disVM/compiler/test_as3_target.c)
checks the SWF22 rejection at the import location.

[Factory and uploads](../src/avm2/stage3d_buffers.cpp) ·
[Arity](../src/avm2/stage3d_buffer_members.cpp) ·
[Constants](../src/avm2/stage3d_profiles.cpp) ·
[Native creation with hint](FVM_GRAPHICS_BUFFER_CREATE_TYPED_USAGE.md) ·
[Native query](FVM_GRAPHICS_BUFFER_USAGE.md).

Historical reference:
[Context3DBufferUsage](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DBufferUsage.html) ·
[Context3D](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3D.html).
