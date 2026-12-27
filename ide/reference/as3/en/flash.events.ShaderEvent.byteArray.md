# flash.events.ShaderEvent.byteArray

[Русский](../ru/flash.events.ShaderEvent.byteArray.md) · [ShaderEvent](flash.events.ShaderEvent.md)

Read/write `byteArray:ByteArray`, default null. Clone shares the buffer and cursor. Assigning a different ByteArray changes only this event’s reference. Set the cursor before reading data, check length and expected endian.

```actionscript
import flash.events.ShaderEvent;
import flash.utils.ByteArray;
var event:ShaderEvent = new ShaderEvent(ShaderEvent.COMPLETE);
event.byteArray = new ByteArray();
event.byteArray.writeFloat(0.75);
event.byteArray.position = 0;
trace(event.byteArray.readFloat()); // 0.75
```

[Detailed API guide](../../../../flashVM/doc/AVM2_SWF10_SHADER_EVENT.md)
