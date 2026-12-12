# DisplayObject.removeEventListener

[English](removeEventListener.md) · [Таймлайн](README.ru.md#таймлайн)

```actionscript
removeEventListener(type:String, listener:Function, useCapture:Boolean = false):void
```

Снимает подписку цели на `Event.ENTER_FRAME`. Передайте ту же функцию или привязанный метод. Оставьте `useCapture` равным `false`. При отсутствии подписки операция ничего не меняет.

[Реализация](../../src/avm2/loader_events.cpp#L94)
