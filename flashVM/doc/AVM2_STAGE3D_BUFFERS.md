# Stage3D geometry buffers (SWF 13 / FP11.0)

[Русский](AVM2_STAGE3D_BUFFERS.ru.md) · [Stage3D lifecycle](AVM2_STAGE3D.md) ·
[Typed native buffers](FVM_GRAPHICS_BUFFER_CREATE_TYPED.md) ·
[Runnable tutorial](../examples/actionscript/swf13_stage3d/README.md)

## Architecture and availability

The first R14 guest geometry slice exposes managed, sealed VertexBuffer3D and
IndexBuffer3D reference types from `flash.display3D`. Only a live Context3D
creates a buffer. No direct construction, raw provider pointer, or native
token is available in ActionScript. Interpreter and JIT share the same C ABI.
Buffers do not require a configured back buffer. Allocation is zero-filled;
the CPU provider owns the actual data.

A native lease record outlives each retired context only until its last
buffer wrapper is collected. Disposing/replacing the context invalidates the
device immediately. A later context cannot accidentally reuse an old wrapper
even if its token has the same numeric value. GC finalization may run in
either order; it never dereferences swept managed objects.

## Reference

All methods run synchronously on the VM owner, require a live receiver
(except disposal), and return void unless stated otherwise. The guest call
must stay within its existing execution work budget. Calls use exact argument
counts; [Buffer usage hint](AVM2_CONTEXT3D_BUFFER_USAGE.md) is admitted at FP12/SWF23 since 0.2776.

| Method | Parameters and result |
| --- | --- |
| `Context3D.createVertexBuffer(numVertices:int, data32PerVertex:int):VertexBuffer3D` | Positive vertex count; 1..64 binary32 components per vertex. Allocates count × components × 4 bytes. |
| `Context3D.createIndexBuffer(numIndices:int):IndexBuffer3D` | Positive number of unsigned 16-bit indices. Allocates count × 2 bytes. |
| `VertexBuffer3D.uploadFromVector(data:Vector.<Number>, startVertex:int, numVertices:int):void` | Copy the first numVertices × data32PerVertex values, converting Number to IEEE binary32, to destination startVertex. |
| `IndexBuffer3D.uploadFromVector(data:Vector.<uint>, startOffset:int, count:int):void` | Copy the first count values (0..65535) to destination startOffset in 16-bit form. |
| `VertexBuffer3D.uploadFromByteArray(data:ByteArray, byteArrayOffset:int, startVertex:int, numVertices:int):void` | Absolute source byte offset; copy complete packed binary32 vertex rows to startVertex. |
| `IndexBuffer3D.uploadFromByteArray(data:ByteArray, byteArrayOffset:int, startOffset:int, count:int):void` | Absolute source byte offset; copy count packed uint16 values to destination startOffset. |
| `VertexBuffer3D.dispose():void`, `IndexBuffer3D.dispose():void` | Release the native allocation immediately. Repeat safely, including after context retirement. Unreachable wrappers also release automatically. |

Upload offsets are nonnegative and destination offsets are measured in
vertices or indices, never bytes. Zero count is a no-op if both source and
destination ranges are valid. ByteArray data must already use little-endian
wire format: the current endian property is not used to transform raw
bytes, and position and endian remain unchanged. No reference to source
Vector or ByteArray is retained. Bounds and all Vector index values are
validated before native mutation. Invalid sizes/ranges raise RangeError;
wrong or null source raises TypeError; a disposed receiver raises Error.
Resource/work exhaustion may fail the VM operation explicitly.

The shared device currently has a 32 MiB logical resource budget and 256
buffers, including all surface bytes in that budget. The VM also checks its
individual byte-allocation limit. This is not a process RSS guarantee.

## Example

```actionscript
var vb:VertexBuffer3D = ctx.createVertexBuffer(3, 2);
var positions:Vector.<Number> = new Vector.<Number>();
positions.push(0, 0, 1, 0, 0, 1);
vb.uploadFromVector(positions, 0, 3);

var ib:IndexBuffer3D = ctx.createIndexBuffer(3);
var order:Vector.<uint> = new Vector.<uint>();
order.push(0, 1, 2);
ib.uploadFromVector(order, 0, 3);
vb.dispose();
ib.dispose();
```

This stores geometry, not a rendered triangle. Texture staging, AGAL and
vertex bindings have separate native contracts. Indexed color drawing is now available separately; depth/stencil,
Stage compositing and real GPU providers remain roadmap work. Native tests inspect every
uploaded byte, resource counters, rollback, forced GC, and old-context
isolation in both interpreter and native JIT.

[Guest implementation](../src/avm2/stage3d_buffers.cpp) ·
[Lease lifecycle](../src/avm2/stage3d_objects.cpp) ·
[Native element upload](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md) ·
[Host oracle](../tests/avm2_stage3d.cpp)

[AS3 vertex attributes](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.md) · [Context3DVertexBufferFormat](AVM2_CONTEXT3D_VERTEX_FORMAT.md).

[Reference color triangle drawing](AVM2_CONTEXT3D_DRAW_TRIANGLES.md).
