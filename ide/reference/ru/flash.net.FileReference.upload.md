# flash.net.FileReference.upload

[English](../en/flash.net.FileReference.upload.md)

Запрашивает передачу ранее выбранного файла. Провайдер Linux запрашивает подтверждение и отправляет multipart POST.

## Синтаксис

```actionscript
upload(url:String, [uploadDataFieldName:String], [testUpload:Boolean]):Boolean
```

## Параметры

- `url` — Адрес, разрешённый хостом. Провайдер Linux ограничивает его источником ролика.
- `uploadDataFieldName` — Необязательное классическое имя поля. Плеер FlashVM отправляет часть Filedata.
- `testUpload` — Необязательный классический пробный режим. FlashVM реализует отправку выбранного файла по правилам согласия провайдера.

## Результат и поведение

True означает принятие в очередь хоста. Плеер удерживает идентичность выбранного файла, проверяет её и сообщает о завершении или ошибке.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет FileReference в SWF 8 через разрешённый хостом диалог или сервис передачи. В самостоятельном плеере Linux диалог GTK подключается отдельно.

## Пример

Используйте разрешённый обработчик передачи того же источника и хост с согласием пользователя и транспортом. Перед отправкой выберите файл через диалог.

```actionscript
var file = new flash.net.FileReference();
var listener = new Object();
listener.onSelect = function(selected) { trace(selected.upload("upload")); };
file.addListener(listener);
choose.onRelease = function() { file.browse(); };
```

## См. также

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.browse](flash.net.FileReference.browse.md) · [flash.net.FileReferenceList.fileList](flash.net.FileReferenceList.fileList.md) · [flash.net.FileReference.cancel](flash.net.FileReference.cancel.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#upload%28%29)
