# flash.net.FileReferenceList.browse

[English](../en/flash.net.FileReferenceList.browse.md)

Просит хост открыть системный диалог выбора файлов. Вызывайте непосредственно из разрешённого действия пользователя.

## Синтаксис

```actionscript
browse([typelist:Array]):Boolean
```

## Параметры

- `typelist` — Необязательный массив фильтров. Провайдер GTK принимает description и строку шаблонов extension через точку с запятой.

## Результат и поведение

True означает принятие запроса диалога хостом. Выбранные файлы приходят через onSelect, закрытие диалога через onCancel.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет FileReferenceList в SWF 8. Для выбора нескольких файлов нужен диалог хоста. Самостоятельный плеер Linux может использовать GTK.

## Пример

Запустите SWF 8 с провайдером выбора файлов. Разместите кнопку choose на шкале времени и активируйте мышью или клавиатурой.

```actionscript
var files = new flash.net.FileReferenceList();
var pictures = new Object();
pictures.description = "Images";
pictures.extension = "*.png;*.jpg";
choose.onRelease = function() { trace(files.browse([pictures])); };
```

## См. также

[flash.net.FileReferenceList](flash.net.FileReferenceList.md) · [flash.net.FileReferenceList.fileList](flash.net.FileReferenceList.fileList.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html#browse%28%29)
