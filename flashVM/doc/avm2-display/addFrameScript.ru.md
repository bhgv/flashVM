# MovieClip.addFrameScript

[English](addFrameScript.md) · [Таймлайн](README.ru.md#таймлайн)

```actionscript
addFrameScript(...pairs):void
```

Принимает пары из индекса кадра с нуля и `Function`. Новая пара заменяет скрипт кадра. `null` удаляет его. FlashVM проверяет все пары перед изменением. Аргумент без пары вызывает `ArgumentError` № 1063, индекс вне диапазона — № 2109. Клип удерживает обработчики до замены, удаления или сборки мусора. При входе в кадр скрипт вызывается после `ENTER_FRAME` этого клипа.

[Реализация](../../src/avm2/timeline.cpp#L191)
