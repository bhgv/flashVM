# Sound.position

[English](../en/Sound.position.md)

Читает позицию воспроизведения источника в миллисекундах. Позиция микшера FlashVM может опережать слышимый вывод.

## Синтаксис

```actionscript
position:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Используйте звуковой символ Bell в текущем ролике и плеер с выводом PCM.

```actionscript
var sound = new Sound();
sound.attachSound("Bell");
sound.start();
trace(sound.position);
```

## См. также

[Sound](Sound.md) · [Sound.duration](Sound.duration.md) · [Sound.start](Sound.start.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#position)
