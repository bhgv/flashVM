# flash.net.FileReference.modificationDate

[English](../en/flash.net.FileReference.modificationDate.md)

Читает время последнего изменения как Date, если его предоставил провайдер выбора файла.

## Синтаксис

```actionscript
modificationDate:Date
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет FileReference в SWF 8 через разрешённый хостом диалог или сервис передачи. В самостоятельном плеере Linux диалог GTK подключается отдельно.

## Пример

Запустите SWF 8 с провайдером выбора файлов. Разместите кнопку choose на шкале времени и активируйте мышью или клавиатурой.

```actionscript
var file = new flash.net.FileReference();
var listener = new Object();
listener.onSelect = function(selected) { if (selected.modificationDate) { trace(selected.modificationDate.getTime()); } };
file.addListener(listener);
choose.onRelease = function() { file.browse(); };
```

## См. также

[flash.net.FileReference](flash.net.FileReference.md) · [Date.getTime](Date.getTime.md) · [flash.net.FileReference.creationDate](flash.net.FileReference.creationDate.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#modificationDate)
