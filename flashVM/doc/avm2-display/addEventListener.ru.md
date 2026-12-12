# DisplayObject.addEventListener

[English](addEventListener.md) · [Таймлайн](README.ru.md#таймлайн)

```actionscript
addEventListener(type:String, listener:Function, useCapture:Boolean = false, priority:int = 0, useWeakReference:Boolean = false):void
```

Устанавливает сильную ссылку на обработчик `Event.ENTER_FRAME` на цели. Оставьте `useCapture` и `useWeakReference` равными `false`. Одинаковый приоритет даёт порядок регистрации. Повторная регистрация того же обработчика сохраняет прежнюю запись.

[Реализация](../../src/avm2/loader_events.cpp#L94)
