# DisplayObject.removeEventListener

[Русский](removeEventListener.ru.md) · [Timeline](README.md#timeline)

```actionscript
removeEventListener(type:String, listener:Function, useCapture:Boolean = false):void
```

Remove an event subscription by type, callback identity and capture flag. A missing subscription has no effect.

[Reference](../AVM2_SCENES_EVENTS.md#stage-and-delivery) · [Implementation](../../src/avm2/loader_events.cpp#L202)
