# flash.events.ShaderEvent.vector

[Русский](../ru/flash.events.ShaderEvent.vector.md) · [ShaderEvent](flash.events.ShaderEvent.md)

Read/write `vector:Vector.<Number>`, default null. Retains the exact numeric Vector type. A dynamic assignment of Vector.<int> fails with TypeError #1034; the old reference is preserved. Clones share elements until a reference is replaced.

```actionscript
import flash.events.ShaderEvent;
var event:ShaderEvent = new ShaderEvent(ShaderEvent.COMPLETE);
event.vector = new Vector.<Number>(1);
event.vector[0] = 2.5;
trace(event.vector[0]); // 2.5
```

[Detailed API guide](../../../../flashVM/doc/AVM2_SWF10_SHADER_EVENT.md)
