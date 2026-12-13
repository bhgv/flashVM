# MovieClip.gotoAndStop

[English](gotoAndStop.md) · [Таймлайн](README.ru.md#таймлайн)

```actionscript
gotoAndStop(frame:Object, scene:String = null):void
```

Выбирает кадр и останавливает проигрывание. Передайте номер с единицы внутри указанной или текущей сцены либо метку. Неизвестный адрес вызывает `ArgumentError` № 2109. Выбранный кадр меняется сразу. Время построения зависит от кадровой фазы. [Порядок переходов](../AVM2_SCENES_EVENTS.ru.md#порядок-переходов)

[Справка](../AVM2_SCENES_EVENTS.ru.md#сцены-и-метки) · [Реализация](../../src/avm2/timeline.cpp#L184)
