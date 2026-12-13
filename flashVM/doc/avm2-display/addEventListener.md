# DisplayObject.addEventListener

[Русский](addEventListener.ru.md) · [Timeline](README.md#timeline)

```actionscript
addEventListener(type:String, listener:Function, useCapture:Boolean = false, priority:int = 0, useWeakReference:Boolean = false):void
```

Register a callback for the named event. `useCapture` selects capture.
Equal priorities preserve registration order. Repeating the same subscription
keeps its existing settings. With `useWeakReference = true`, the subscription
leaves the function collectible. Keep a strong reference while delivery is
needed. The listener stops receiving events once its function is collected.

[Reference](../AVM2_SCENES_EVENTS.md#stage-and-delivery) · [Implementation](../../src/avm2/loader_events.cpp#L217)
