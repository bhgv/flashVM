# Sound.onLoad

[English](../en/Sound.onLoad.md)

Получает результат загрузки внешнего Sound.

## Синтаксис

```actionscript
onLoad:Function
```

## Параметры

- `callback argument` — Логический признак успешной загрузки.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM доставляет вызов на потоке владельца ролика при активном провайдере мультимедиа.

## Пример

Положите bell.mp3 рядом с SWF и включите загрузку.

```actionscript
var sound = new Sound();
sound.onLoad = function(success) { if (success) { sound.start(); } };
sound.loadSound("bell.mp3", false);
```

## См. также

[Sound.loadSound](Sound.loadSound.md) · [Sound.start](Sound.start.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#onLoad)
