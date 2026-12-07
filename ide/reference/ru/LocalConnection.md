# LocalConnection

[English](../en/LocalConnection.md)

Обменивается именованными асинхронными сообщениями между контекстами роликов. Получатель регистрирует имя, отправитель указывает это имя и метод.

## Синтаксис

```actionscript
LocalConnection()
```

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

[LocalConnection.connect](LocalConnection.connect.md) · [LocalConnection.send](LocalConnection.send.md) · [LocalConnection.close](LocalConnection.close.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CONNECTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LocalConnection.html)
