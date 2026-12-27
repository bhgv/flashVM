# Context3D.createIndexBuffer

[Русский](AVM2_CONTEXT3D_CREATE_INDEX_BUFFER.ru.md) · [Stage3D buffers](AVM2_STAGE3D_BUFFERS.md) · [Tutorial](../examples/actionscript/swf13_stage3d_buffers/README.md)

Allocate an independent, zero-initialized index buffer. Each index can address a vertex by a 16-bit value.

## Syntax

```actionscript
createIndexBuffer(numIndices:int):IndexBuffer3D
```

## Parameters

| Name | Meaning |
| --- | --- |
| `numIndices` | Positive index count; two bytes per index. |

## Result and ownership

Returns a managed IndexBuffer3D owning a native token. Invalid count or byte-product overflow raises RangeError. Device budget or allocation failure propagates the VM error. No draw or vertex binding is performed.

## Availability

FP11.0 / SWF 13. Import the class from flash.display3D. Synchronous on the VM owner, shared native work budget. No physical GPU or network wait. Historical exact error IDs are not yet certified.

## Example

```actionscript
ctx.createIndexBuffer(3);
```

See the complete tutorial above for context and lifecycle.

[Implementation](../src/avm2/stage3d_buffers.cpp#L168) · [C API](FVM_GRAPHICS_BUFFER_CREATE_TYPED.md).
