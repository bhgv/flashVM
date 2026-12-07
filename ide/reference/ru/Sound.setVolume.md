# Sound.setVolume

[English](../en/Sound.setVolume.md)

Задаёт громкость группы. При дальнейшей работе микшера активные голоса используют новое значение.

## Синтаксис

```actionscript
setVolume(value:Number):Void
```

## Параметры

- `value` — Громкость по шкале 0–100 процентов. Ноль выключает звук, 100 даёт полное усиление.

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

[Sound](Sound.md) · [Sound.getVolume](Sound.getVolume.md) · [Sound.setPan](Sound.setPan.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#setVolume%28%29)
