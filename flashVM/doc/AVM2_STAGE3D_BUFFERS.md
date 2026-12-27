# Stage3D geometry buffers (FP11.0 / SWF 13)

[Русский](AVM2_STAGE3D_BUFFERS.ru.md) · [Context lifecycle](AVM2_STAGE3D.md) · [C ABI](FVM_GRAPHICS_BUFFER_CREATE_TYPED.md) · [Tutorial](../examples/actionscript/swf13_stage3d_buffers/README.md)

## API

| Method | Contract |
| --- | --- |
| [`Context3D.createVertexBuffer`](AVM2_CONTEXT3D_CREATE_VERTEX_BUFFER.md)`(numVertices:int, data32PerVertex:int):VertexBuffer3D` | Positive count, 1–64 IEEE binary32 components per vertex. Zero-filled device-owned storage. |
| [`Context3D.createIndexBuffer`](AVM2_CONTEXT3D_CREATE_INDEX_BUFFER.md)`(numIndices:int):IndexBuffer3D` | Positive count, packed unsigned 16-bit indices. |
| [`VertexBuffer3D.uploadFromVector`](AVM2_VERTEX_BUFFER_UPLOAD_VECTOR.md)`(data:Vector.<Number>, startVertex:int, numVertices:int):void` | Copy from vector element zero into the destination range; narrow each component to binary32, with signed zero and canonical quiet NaN. |
| [`IndexBuffer3D.uploadFromVector`](AVM2_INDEX_BUFFER_UPLOAD_VECTOR.md)`(data:Vector.<uint>, startOffset:int, count:int):void` | Copy from vector element zero, using the low 16 bits of each uint. |
| [`VertexBuffer3D.uploadFromByteArray`](AVM2_VERTEX_BUFFER_UPLOAD_BYTES.md)`(data:ByteArray, byteArrayOffset:int, startVertex:int, numVertices:int):void` | Copy packed little-endian bytes from the explicit byte offset. |
| [`IndexBuffer3D.uploadFromByteArray`](AVM2_INDEX_BUFFER_UPLOAD_BYTES.md)`(data:ByteArray, byteArrayOffset:int, startOffset:int, count:int):void` | Same, with two bytes per index. |
| [`VertexBuffer3D.dispose`](AVM2_VERTEX_BUFFER_DISPOSE.md)`():void`, [`IndexBuffer3D.dispose():void`](AVM2_INDEX_BUFFER_DISPOSE.md) | Release the native token immediately; repeated disposal is harmless. |

Factories are methods on a live Context3D, not public constructors. Buffer inputs are copied synchronously; source changes or collection do not change copied storage. Source offsets and destination ranges are independent. ByteArray endian and position are not changed and do not reinterpret a packed byte image. Zero-length ranges (even at the end) are accepted as no-ops; negative ranges and short source data raise RangeError, wrong source specialization raises TypeError. Device limits apply to all resources together.

## Ownership and native execution

The managed facade retains its originating Context3D as an ordinary GC edge.
The native resource holds a lease on an identity record and a device-local token, not another VM object pointer. Context disposal or movie replacement destroys payloads immediately and invalidates every lease. The identity record remains until all leases are released, so neither a recycled device address nor finalization order can admit an old handle. Upload uses the shared native token registry and validates the whole range before any provider callback. Both AVM2 engines call the same code and use the shared native work budget.

See [implementation](../src/avm2/stage3d_buffers.cpp), [typed C API](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md), and [host accounting](FVM_STAGE3D_INFO.md). The reference fixture is compiled into SWF outside Git.

## Limits

This is FP11.0 storage and lifecycle, not drawing or a GPU driver. Usage hints from later profiles, vertex attribute binding, Program3D, textures, depth/stencil, shader execution and Stage composition are open. Physical Flash Player error numbers and the handling of binary32 edge rounding need an external historical oracle. The test observes native resource count/bytes, retirement and both execution engines; actual rendering of uploaded bytes is a later acceptance gate.

Historical API reference: [VertexBuffer3D](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/VertexBuffer3D.html), [IndexBuffer3D](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/IndexBuffer3D.html).
