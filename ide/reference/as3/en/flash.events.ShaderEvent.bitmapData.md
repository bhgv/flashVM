# flash.events.ShaderEvent.bitmapData

[Русский](../ru/flash.events.ShaderEvent.bitmapData.md) · [ShaderEvent](flash.events.ShaderEvent.md)

Read/write `bitmapData:BitmapData`, default null. The event and its clones hold references, not raster copies. Change or dispose the raster only when its other users permit; assigning null releases this event’s reference.

```actionscript
import flash.events.ShaderEvent;
import flash.display.BitmapData;
var event:ShaderEvent = new ShaderEvent(ShaderEvent.COMPLETE);
event.bitmapData = new BitmapData(1, 1, false, 0x123456);
trace(event.bitmapData.width); // 1
```

[Detailed API guide](../../../../flashVM/doc/AVM2_SWF10_SHADER_EVENT.md)
