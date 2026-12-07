# flash.net.FileReference

[English](../en/flash.net.FileReference.md)

Просит хост выбрать файл или место сохранения. FlashVM хранит непрозрачный результат выбора и выдаёт метаданные, например имя, размер и тип.

## Синтаксис

```actionscript
FileReference()
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет FileReference в SWF 8 через разрешённый хостом диалог или сервис передачи. В самостоятельном плеере Linux диалог GTK подключается отдельно.

## Пример

Запустите SWF 8 с провайдером выбора файлов. Разместите кнопку choose на шкале времени и активируйте мышью или клавиатурой.

```actionscript
var file = new flash.net.FileReference();
var listener = new Object();
listener.onSelect = function(selected) { trace(selected.name); };
file.addListener(listener);
choose.onRelease = function() { file.browse(); };
```

## См. также

[flash.net.FileReference.browse](flash.net.FileReference.browse.md) · [flash.net.FileReference.upload](flash.net.FileReference.upload.md) · [flash.net.FileReference.download](flash.net.FileReference.download.md) · [flash.net.FileReferenceList](flash.net.FileReferenceList.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html)
