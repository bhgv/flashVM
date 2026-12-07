# Sound.getBytesTotal

[English](../en/Sound.getBytesTotal.md)

Читает полный размер текущего запроса MP3 в байтах. Ноль может означать, что размер пока неизвестен.

## Синтаксис

```actionscript
getBytesTotal():Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Предоставьте bell.mp3 через провайдер ресурсов.

```actionscript
var sound = new Sound();
sound.onLoad = function(ready) { trace(sound.getBytesTotal()); };
sound.loadSound("bell.mp3", false);
```

## См. также

[Sound](Sound.md) · [Sound.getBytesLoaded](Sound.getBytesLoaded.md) · [Sound.loadSound](Sound.loadSound.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#getBytesTotal%28%29)
