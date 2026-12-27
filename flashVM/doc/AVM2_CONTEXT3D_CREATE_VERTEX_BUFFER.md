# Context3D.createVertexBuffer

[Русский](AVM2_CONTEXT3D_CREATE_VERTEX_BUFFER.ru.md) · [Stage3D buffers](AVM2_STAGE3D_BUFFERS.md) · [Tutorial](../examples/actionscript/swf13_stage3d_buffers/README.md)

Allocate a zero-initialized vertex buffer on the owning Context3D. A vertex consists of a fixed number of packed 32-bit components.

## Syntax

```actionscript
createVertexBuffer(numVertices:int, data32PerVertex:int):VertexBuffer3D
```

## Parameters

| Name | Meaning |
| --- | --- |
| `numVertices` | Positive vertex count. |
| `data32PerVertex` | 1–64 binary32 components per vertex; each consumes four bytes. |

## Result and ownership

Returns a managed VertexBuffer3D owning a native token; no public constructor. Invalid counts or byte-product overflow raise RangeError. Device budget or allocation failures propagate the underlying VM error. No back buffer is required.

## Availability

FP11.0 / SWF 13. Import the class from flash.display3D. Synchronous on the VM owner, shared native work budget. No physical GPU or network wait. Historical exact error IDs are not yet certified.

## Example

```actionscript
ctx.createVertexBuffer(3, 2);
```

See the complete tutorial above for context and lifecycle.

[Implementation](../src/avm2/stage3d_buffers.cpp#L168) · [C API](FVM_GRAPHICS_BUFFER_CREATE_TYPED.md).
