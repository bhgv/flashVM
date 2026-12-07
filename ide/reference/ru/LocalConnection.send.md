# LocalConnection.send

[English](../en/LocalConnection.send.md)

Ставит в очередь вызов метода именованного получателя. FlashVM копирует аргументы как AMF0 при отправке с лимитом 40 КиБ.

## Синтаксис

```actionscript
send(connectionName:String, methodName:String, [...args]):Boolean
```

## Параметры

- `connectionName` — Имя получателя. Форма домен:имя выбирает конкретный домен.
- `methodName` — Метод, предоставленный получателем.
- `args` — Необязательные позиционные значения AMF0, например строки, массивы или обычные объекты.

## Результат и поведение

True означает принятие в очередь. После маршрутизации и проверки допуска onStatus отправителя сообщает status или error. Получатель владеет своими декодированными данными.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM поддерживает сообщения AMF0 в SWF 6–8. Помимо контекстов одного runtime, Linux-хост может включить обмен между процессами одного пользователя.

## Пример

```actionscript
var receiver = new LocalConnection();
receiver.updateLabel = function(text) { trace(text); };
receiver.connect("preview");
var sender = new LocalConnection();
sender.send("preview", "updateLabel", "Ready");
```

## См. также

[LocalConnection](LocalConnection.md) · [LocalConnection.connect](LocalConnection.connect.md) · [LocalConnection.domain](LocalConnection.domain.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CONNECTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LocalConnection.html#send%28%29)
