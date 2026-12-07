# Sound.getVolume

[English](../en/Sound.getVolume.md)

Читает громкость управляемой группы звука в процентах по шкале 0–100.

## Синтаксис

```actionscript
getVolume():Number
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Используйте звуковой символ Bell в текущем ролике и плеер с выводом PCM.

```actionscript
var sound = new Sound();
sound.setVolume(60);
trace(sound.getVolume());
```

## См. также

[Sound](Sound.md) · [Sound.setVolume](Sound.setVolume.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#getVolume%28%29)
