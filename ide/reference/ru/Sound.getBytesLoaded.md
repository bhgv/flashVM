# Sound.getBytesLoaded

[English](../en/Sound.getBytesLoaded.md)

Читает количество полученных байтов текущего запроса внешнего MP3.

## Синтаксис

```actionscript
getBytesLoaded():Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Предоставьте bell.mp3 через провайдер ресурсов.

```actionscript
var sound = new Sound();
sound.onLoad = function(ready) { trace(sound.getBytesLoaded()); };
sound.loadSound("bell.mp3", false);
```

## См. также

[Sound](Sound.md) · [Sound.getBytesTotal](Sound.getBytesTotal.md) · [Sound.loadSound](Sound.loadSound.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#getBytesLoaded%28%29)
