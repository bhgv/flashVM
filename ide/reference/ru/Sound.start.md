# Sound.start

[English](../en/Sound.start.md)

Запускает подключённый или загруженный источник. Обработчик завершения может сработать после окончания последнего запуска и всех повторов.

## Синтаксис

```actionscript
start([secondOffset:Number], [loops:Number]):Void
```

## Параметры

- `secondOffset` — Смещение от начала источника в секундах. По умолчанию ноль.
- `loops` — Число проигрываний, по умолчанию одно.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Используйте звуковой символ Bell в текущем ролике и плеер с выводом PCM.

```actionscript
var sound = new Sound();
sound.attachSound("Bell");
sound.onSoundComplete = function() { trace("Finished"); };
sound.start(0, 2);
```

## См. также

[Sound](Sound.md) · [Sound.stop](Sound.stop.md) · [Sound.position](Sound.position.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#start%28%29)
