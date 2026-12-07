# flash.net.FileReference.browse

[English](../en/flash.net.FileReference.browse.md)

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
- FlashVM предоставляет FileReference в SWF 8 через разрешённый хостом диалог или сервис передачи. В самостоятельном плеере Linux диалог GTK подключается отдельно.

## Пример

Запустите SWF 8 с провайдером выбора файлов. Разместите кнопку choose на шкале времени и активируйте мышью или клавиатурой.

```actionscript
var file = new flash.net.FileReference();
var pictures = new Object();
pictures.description = "Images";
pictures.extension = "*.png;*.jpg";
choose.onRelease = function() { trace(file.browse([pictures])); };
```

## См. также

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.name](flash.net.FileReference.name.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#browse%28%29)
