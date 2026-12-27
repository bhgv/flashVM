# Context3D.setVertexBufferAt

[Русский](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.ru.md) · [Geometry](AVM2_STAGE3D_BUFFERS.md) · [Formats](AVM2_CONTEXT3D_VERTEX_FORMAT.md) · [Native binding](FVM_GRAPHICS_VERTEX_BIND.md)

## Syntax

```actionscript
public function setVertexBufferAt(index:int, buffer:VertexBuffer3D,
    bufferOffset:int = 0, format:String = "float4"):void
```

Choose the live VertexBuffer3D that supplies one AGAL vertex input on a live
Context3D. `index` is the attribute number 0–7, `buffer` must belong to this
context, `bufferOffset` counts 32-bit words from the start of each vertex.
`format` determines the required width (1–4 words, or one for BYTES_4).
The full span must fit the buffer's immutable stride. By default the first
four words form xyzw. Passing null (or undefined) removes the slot; after
conversion of optional parameters, offset and format are ignored in that case.

The method returns void. Invalid indices, spans, formats or stale/foreign
buffers raise ArgumentError 2004. Wrong buffer type raises TypeError 1034;
retired context raises Error. Failed selection preserves the prior binding.
The managed context strongly retains each selected wrapper until unbound,
replaced or disposed. Disposing one wrapper clears all its matching slots.
GC finalization never follows the weak reverse reference. Context disposal
invalidates all slots and tokens. No GPU or window is required. Both AVM2
engines invoke the same owner-thread native path without provider callbacks.
A later draw pipeline will use these bindings; this call does not draw.

Available from FP11.0 / SWF13 in FlashVM. The native packed byte-order and
missing-lane conventions are documented under [vertex_read](FVM_GRAPHICS_VERTEX_READ.md);
independent Adobe edge behavior is not verified. See the [source-built
SWF tutorial](../examples/actionscript/swf13_stage3d/README.md).

[Reference color triangle drawing](AVM2_CONTEXT3D_DRAW_TRIANGLES.md).
