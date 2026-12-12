# MovieClip.gotoAndPlay

[English](gotoAndPlay.md) · [Таймлайн](README.ru.md#таймлайн)

```actionscript
gotoAndPlay(frame:Object, scene:String = null):void
```

Выбирает кадр и продолжает проигрывание. Передайте номер с единицы или метку. Отсутствующая метка, номер за пределами клипа или имя сцены вызывают `ArgumentError` № 2109. Действия выбранного кадра выполняются на следующем тике.

[Реализация](../../src/avm2/timeline.cpp#L261)
