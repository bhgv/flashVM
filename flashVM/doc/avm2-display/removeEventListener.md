# DisplayObject.removeEventListener

[Русский](removeEventListener.ru.md) · [Timeline](README.md#timeline)

```actionscript
removeEventListener(type:String, listener:Function, useCapture:Boolean = false):void
```

Remove a target listener for `Event.ENTER_FRAME`. Pass the same function or bound method used to register it. Leave `useCapture` false. A missing registration has no effect.

[Implementation](../../src/avm2/loader_events.cpp#L94)
