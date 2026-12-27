# flash.events.ShaderEvent.toString

[Русский](../ru/flash.events.ShaderEvent.toString.md) · [ShaderEvent](flash.events.ShaderEvent.md)

`toString():String` takes no arguments. Formats the event’s type, flags, phase and the bitmapData, byteArray and vector references with the shared Event formatter.

```actionscript
import flash.events.ShaderEvent;
var event:ShaderEvent = new ShaderEvent(ShaderEvent.COMPLETE);
trace(event.toString());
```

[Detailed API guide](../../../../flashVM/doc/AVM2_SWF10_SHADER_EVENT.md)
