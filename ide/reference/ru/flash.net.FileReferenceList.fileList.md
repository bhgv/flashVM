# flash.net.FileReferenceList.fileList

[English](../en/flash.net.FileReferenceList.fileList.md)

Читает массив последнего успешного выбора нескольких файлов. Каждый элемент содержит собственный результат выбора и метаданные.

## Синтаксис

```actionscript
fileList:Array
```

## Результат и поведение

Изначально массив пуст. После отмены или недействительного выбора последнее опубликованное значение сохраняется.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет FileReferenceList в SWF 8. Для выбора нескольких файлов нужен диалог хоста. Самостоятельный плеер Linux может использовать GTK.

## Пример

Запустите SWF 8 с провайдером выбора файлов. Разместите кнопку choose на шкале времени и активируйте мышью или клавиатурой.

```actionscript
var files = new flash.net.FileReferenceList();
var listener = new Object();
listener.onSelect = function(list) { var selections = list.fileList; if (selections.length) { trace(selections[0].name); } };
files.addListener(listener);
choose.onRelease = function() { files.browse(); };
```

## См. также

[flash.net.FileReferenceList](flash.net.FileReferenceList.md) · [flash.net.FileReferenceList.browse](flash.net.FileReferenceList.browse.md) · [flash.net.FileReference.upload](flash.net.FileReference.upload.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html#fileList)
