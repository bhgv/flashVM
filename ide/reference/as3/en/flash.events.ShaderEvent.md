# flash.events.ShaderEvent

[Русский](../ru/flash.events.ShaderEvent.md)

SWF 10 Event subclass with three managed shader result references. Supports construction, clone, read/write access, ordinary dispatch and GC. Automatic ShaderJob completion delivery is not implemented.

## Constructor

```actionscript
new ShaderEvent(type:String, bubbles:Boolean = false,
                cancelable:Boolean = false, bitmap:BitmapData = null,
                array:ByteArray = null, vector:Vector.<Number> = null)
```

- type is the required event type, normally COMPLETE.
- bubbles and cancelable control propagation and cancellation.
- bitmap, array and vector are retained references, default null. No copy.

## Members

- [COMPLETE](flash.events.ShaderEvent.COMPLETE.md)
- [bitmapData](flash.events.ShaderEvent.bitmapData.md)
- [byteArray](flash.events.ShaderEvent.byteArray.md)
- [vector](flash.events.ShaderEvent.vector.md)
- [clone](flash.events.ShaderEvent.clone.md)
- [toString](flash.events.ShaderEvent.toString.md)

[Detailed API guide](../../../../flashVM/doc/AVM2_SWF10_SHADER_EVENT.md) · [Runnable tutorial](../../../../flashVM/examples/actionscript/swf10_shader_event/README.md)
