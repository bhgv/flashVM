# flash.net.FileReference.download

[English](../en/flash.net.FileReference.download.md)

Запрашивает загрузку и выбор места сохранения. Хост Linux публикует файл после успешного завершения передачи.

## Синтаксис

```actionscript
download(url:String, [defaultFileName:String]):Boolean
```

## Параметры

- `url` — Ресурс для загрузки. Провайдер Linux требует совпадения схемы, узла и порта ролика.
- `defaultFileName` — Необязательное предлагаемое имя файла без каталогов. Хост выбирает реальное место с согласия пользователя.

## Результат и поведение

True означает принятие в очередь. Обрабатывайте onComplete, onIOError и onCancel. Провайдер Linux отклоняет уже занятое имя назначения.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет FileReference в SWF 8 через разрешённый хостом диалог или сервис передачи. В самостоятельном плеере Linux диалог GTK подключается отдельно.

## Пример

Используйте разрешённый обработчик передачи того же источника и хост с согласием пользователя и транспортом. Перед отправкой выберите файл через диалог.

```actionscript
var file = new flash.net.FileReference();
choose.onRelease = function() { trace(file.download("manual.txt", "manual.txt")); };
```

## См. также

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.cancel](flash.net.FileReference.cancel.md) · [flash.net.FileReference.upload](flash.net.FileReference.upload.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#download%28%29)
