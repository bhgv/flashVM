# Sound.getPan

[English](../en/Sound.getPan.md)

Читает баланс стерео от −100 слева через ноль в центре до 100 справа.

## Синтаксис

```actionscript
getPan():Number
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Используйте звуковой символ Bell в текущем ролике и плеер с выводом PCM.

```actionscript
var sound = new Sound();
sound.setPan(25);
trace(sound.getPan());
```

## См. также

[Sound](Sound.md) · [Sound.setPan](Sound.setPan.md) · [Sound.getTransform](Sound.getTransform.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#getPan%28%29)
