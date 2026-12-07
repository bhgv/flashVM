# LocalConnection.close

[English](../en/LocalConnection.close.md)

Снимает регистрацию получателя и освобождает его имя. Для следующих сообщений потребуется зарегистрированный адресат.

## Синтаксис

```actionscript
close():Void
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM поддерживает сообщения AMF0 в SWF 6–8. Помимо контекстов одного runtime, Linux-хост может включить обмен между процессами одного пользователя.

## Пример

```actionscript
var receiver = new LocalConnection();
receiver.updateLabel = function(text) { trace(text); };
receiver.connect("preview");
receiver.close();
```

## См. также

[LocalConnection](LocalConnection.md) · [LocalConnection.connect](LocalConnection.connect.md) · [LocalConnection.send](LocalConnection.send.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CONNECTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LocalConnection.html#close%28%29)
