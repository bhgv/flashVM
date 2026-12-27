# VertexBuffer3D.dispose

[Русский](AVM2_VERTEX_BUFFER_DISPOSE.ru.md) · [Stage3D buffers](AVM2_STAGE3D_BUFFERS.md) · [Tutorial](../examples/actionscript/swf13_stage3d_buffers/README.md)

Release the native buffer token and the managed reference to its original context. This also handles a lease whose context was retired earlier.

## Syntax

```actionscript
dispose():void
```

## Parameters

No arguments.

## Result and ownership

Returns void; repeated dispose is a no-op. No other buffer is changed; the token cannot be reused by its old facade. Future uploads fail. GC uses the same native finalizer.

## Availability

FP11.0 / SWF 13. Import the class from flash.display3D. Synchronous on the VM owner, shared native work budget. No physical GPU or network wait. Historical exact error IDs are not yet certified.

## Example

```actionscript
vertices.dispose();
```

See the complete tutorial above for context and lifecycle.

[Implementation](../src/avm2/stage3d_buffers.cpp#L42) · [C API](FVM_GRAPHICS_BUFFER_DISPOSE.md).
