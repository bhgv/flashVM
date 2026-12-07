# flash.net.FileReference.cancel

[English](../en/flash.net.FileReference.cancel.md)

Отменяет ожидающую операцию объекта и отсекает поздние события её завершения.

## Синтаксис

```actionscript
cancel():Void
```

## Результат и поведение

Вызов после завершения сохраняет последний выбор. При отмене загрузки плеер удаляет неопубликованные данные.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет FileReference в SWF 8 через разрешённый хостом диалог или сервис передачи. В самостоятельном плеере Linux диалог GTK подключается отдельно.

## Пример

Разместите на шкале времени кнопки choose и stopButton. Запустите с провайдером, поддерживающим отмену.

```actionscript
var file = new flash.net.FileReference();
choose.onRelease = function() { file.browse(); };
stopButton.onRelease = function() { file.cancel(); };
```

## См. также

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.browse](flash.net.FileReference.browse.md) · [flash.net.FileReference.download](flash.net.FileReference.download.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#cancel%28%29)
