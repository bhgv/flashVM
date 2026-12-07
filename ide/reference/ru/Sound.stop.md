# Sound.stop

[English](../en/Sound.stop.md)

Останавливает выбранное воспроизведение и отменяет его обработчик завершения. Идентификатор ограничивает остановку одним звуком.

## Синтаксис

```actionscript
stop([linkageID:String]):Void
```

## Параметры

- `linkageID` — Необязательный идентификатор символа. Без него останавливается выбранная группа, а для связанного Sound без цели — звук ролика. Объект внешнего MP3 останавливает собственные внешние голоса.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Используйте звуковой символ Bell в текущем ролике и плеер с выводом PCM.

```actionscript
var sound = new Sound();
sound.attachSound("Bell");
sound.start();
var timer = setTimeout(function() { sound.stop("Bell"); }, 250);
```

## См. также

[Sound](Sound.md) · [Sound.start](Sound.start.md) · [stopAllSounds](stopAllSounds.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#stop%28%29)
