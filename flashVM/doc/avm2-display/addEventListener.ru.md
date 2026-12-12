# DisplayObject.addEventListener

[English](addEventListener.md) · [Таймлайн](README.ru.md#таймлайн)

```actionscript
addEventListener(type:String, listener:Function, useCapture:Boolean = false, priority:int = 0, useWeakReference:Boolean = false):void
```

Регистрирует сильный обработчик именованного события. `useCapture` выбирает захват. Одинаковый приоритет даёт порядок регистрации. Повтор той же подписки сохраняет прежнюю запись. Параметр `useWeakReference` поддерживается со значением `false`.

[Справка](../AVM2_SCENES_EVENTS.ru.md#stage-и-доставка-событий) · [Реализация](../../src/avm2/loader_events.cpp#L202)
