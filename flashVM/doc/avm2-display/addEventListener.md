# DisplayObject.addEventListener

[Русский](addEventListener.ru.md) · [Timeline](README.md#timeline)

```actionscript
addEventListener(type:String, listener:Function, useCapture:Boolean = false, priority:int = 0, useWeakReference:Boolean = false):void
```

Register a strong callback for `Event.ENTER_FRAME` on the target. Leave `useCapture` and `useWeakReference` false. Equal-priority callbacks run in registration order. Re-registering the same callback leaves its existing entry in place.

[Implementation](../../src/avm2/loader_events.cpp#L94)
