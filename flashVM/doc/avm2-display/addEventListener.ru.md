# DisplayObject.addEventListener

[English](addEventListener.md) · [Таймлайн](README.ru.md#таймлайн)

```actionscript
addEventListener(type:String, listener:Function, useCapture:Boolean = false, priority:int = 0, useWeakReference:Boolean = false):void
```

Регистрирует обработчик именованного события. `useCapture` выбирает фазу захвата.
При равном приоритете действует порядок регистрации. Повтор той же подписки
сохраняет прежние параметры. При `useWeakReference = true` подписка не
удерживает функцию. Храните отдельную сильную ссылку, пока нужны вызовы.
После освобождения функции сборщиком подписка перестаёт срабатывать.

[Справка](../AVM2_SCENES_EVENTS.ru.md#stage-и-доставка-событий) · [Реализация](../../src/avm2/loader_events.cpp#L217)
