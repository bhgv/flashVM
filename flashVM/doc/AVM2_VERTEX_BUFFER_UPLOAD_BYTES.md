# VertexBuffer3D.uploadFromByteArray

[Русский](AVM2_VERTEX_BUFFER_UPLOAD_BYTES.ru.md) · [Stage3D buffers](AVM2_STAGE3D_BUFFERS.md) · [Tutorial](../examples/actionscript/swf13_stage3d_buffers/README.md)

Copy packed little-endian wire bytes from a ByteArray without changing its cursor.

## Syntax

```actionscript
uploadFromByteArray(data:ByteArray, byteArrayOffset:int, startVertex:int, numVertices:int):void
```

## Parameters

| Name | Meaning |
| --- | --- |
| `data` | ByteArray containing raw binary32 vertex components. |
| `byteArrayOffset` | Nonnegative byte offset from the beginning of the readable prefix. |
| `startVertex` | Nonnegative destination element index, not a byte offset. |
| `numVertices` | Nonnegative number of destination elements. Zero is a no-op; the source must contain the entire requested range. |

## Result and ownership

Returns void. RangeError for negative/out-of-bounds ranges or short source; TypeError for a wrong source type; Error for a disposed or retired owner. The entire range is checked before a synchronous provider copy. The source remains owned by the caller.

## Availability

FP11.0 / SWF 13. Import the class from flash.display3D. Synchronous on the VM owner, shared native work budget. No physical GPU or network wait. Historical exact error IDs are not yet certified.

## Example

```actionscript
vertices.uploadFromByteArray(bytes, 1, 1, 1);
```

See the complete tutorial above for context and lifecycle.

[Implementation](../src/avm2/stage3d_buffers.cpp#L141) · [C API](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md).
