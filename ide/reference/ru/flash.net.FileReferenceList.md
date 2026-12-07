# flash.net.FileReferenceList

[English](../en/flash.net.FileReferenceList.md)

Просит хост выбрать несколько файлов. Каждый выбранный элемент — отдельный FileReference. Пустой выбор сохраняет прежний список.

## Синтаксис

```actionscript
FileReferenceList()
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет FileReferenceList в SWF 8. Для выбора нескольких файлов нужен диалог хоста. Самостоятельный плеер Linux может использовать GTK.

## Пример

Запустите SWF 8 с провайдером выбора файлов. Разместите кнопку choose на шкале времени и активируйте мышью или клавиатурой.

```actionscript
var files = new flash.net.FileReferenceList();
var listener = new Object();
listener.onSelect = function(list) { trace(list.fileList.length); };
files.addListener(listener);
choose.onRelease = function() { files.browse(); };
```

## См. также

[flash.net.FileReferenceList.browse](flash.net.FileReferenceList.browse.md) · [flash.net.FileReferenceList.fileList](flash.net.FileReferenceList.fileList.md) · [flash.net.FileReference](flash.net.FileReference.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html)
