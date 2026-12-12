# DisplayObject.removeEventListener

[English](removeEventListener.md) · [Таймлайн](README.ru.md#таймлайн)

```actionscript
removeEventListener(type:String, listener:Function, useCapture:Boolean = false):void
```

Снимает подписку на событие. Передайте прежнее имя, обработчик и значение `useCapture`. При отсутствии подписки операция ничего не меняет.

[Справка](../AVM2_SCENES_EVENTS.ru.md#stage-и-доставка-событий) · [Реализация](../../src/avm2/loader_events.cpp#L202)
