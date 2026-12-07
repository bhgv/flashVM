# Sound.duration

[English](../en/Sound.duration.md)

Читает длительность выбранного звука в миллисекундах. Для хода внешней загрузки используйте getBytesLoaded.

## Синтаксис

```actionscript
duration:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Используйте звуковой символ Bell в текущем ролике и плеер с выводом PCM.

```actionscript
var sound = new Sound();
sound.attachSound("Bell");
trace(sound.duration);
```

## См. также

[Sound](Sound.md) · [Sound.position](Sound.position.md) · [Sound.getBytesLoaded](Sound.getBytesLoaded.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#duration)
