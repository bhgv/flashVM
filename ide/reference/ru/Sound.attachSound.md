# Sound.attachSound

[English](../en/Sound.attachSound.md)

Выбирает экспортированный звук по идентификатору библиотеки и читает длительность. Для запуска вызовите start.

## Синтаксис

```actionscript
attachSound(id:String):Void
```

## Параметры

- `id` — Идентификатор экспортированного звука в выбранной библиотеке ролика.

## Результат и поведение

Доступный объект Sound может удерживать источник из загруженной библиотеки после выгрузки клипа.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Используйте звуковой символ Bell в текущем ролике и плеер с выводом PCM.

```actionscript
var sound = new Sound();
sound.attachSound("Bell");
trace(sound.duration);
```

## См. также

[Sound](Sound.md) · [Sound.duration](Sound.duration.md) · [Sound.start](Sound.start.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#attachSound%28%29)
