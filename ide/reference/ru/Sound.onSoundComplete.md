# Sound.onSoundComplete

[English](../en/Sound.onSoundComplete.md)

Получает уведомление после завершения всех повторов запущенного звука.

## Синтаксис

```actionscript
onSoundComplete:Function
```

## Результат и поведение

У обработчика нет аргументов. Остановка или сброс источника отменяет ожидающее завершение.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM доставляет вызов на потоке владельца ролика при активном провайдере мультимедиа.

## Пример

Экспортируйте звук под идентификатором Bell.

```actionscript
var bell = new Sound();
bell.attachSound("Bell");
bell.onSoundComplete = function() { trace("Finished"); };
bell.start(0, 2);
```

## См. также

[Sound.start](Sound.start.md) · [Sound.stop](Sound.stop.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#onSoundComplete)
