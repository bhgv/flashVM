# flash.events.ShaderEvent.clone

[Русский](../ru/flash.events.ShaderEvent.clone.md) · [ShaderEvent](flash.events.ShaderEvent.md)

`clone():Event` takes no arguments and returns a new ShaderEvent with independent slots and the same type, flags and three managed references. Does not copy the contents or retain the dispatch target and cancellation state.

```actionscript
import flash.events.ShaderEvent;
var event:ShaderEvent = new ShaderEvent(ShaderEvent.COMPLETE);
event.vector = new Vector.<Number>(1);
var copy:ShaderEvent = event.clone() as ShaderEvent;
trace(copy.vector === event.vector); // true
```

[Detailed API guide](../../../../flashVM/doc/AVM2_SWF10_SHADER_EVENT.md)
