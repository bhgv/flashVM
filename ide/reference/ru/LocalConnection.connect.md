# LocalConnection.connect

[English](../en/LocalConnection.connect.md)

Регистрирует объект как получателя для одного имени. Доставка метода происходит позднее через цикл владельца.

## Синтаксис

```actionscript
connect(connectionName:String):Boolean
```

## Параметры

- `connectionName` — Имя канала без учёта регистра. Обычное имя относится к текущему домену. Неквалифицированное имя с начальным _ выбирает общее имя.

## Результат и поведение

Возвращает признак регистрации. После освобождения получателя имя можно зарегистрировать снова.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM поддерживает сообщения AMF0 в SWF 6–8. Помимо контекстов одного runtime, Linux-хост может включить обмен между процессами одного пользователя.

## Пример

```actionscript
var receiver = new LocalConnection();
receiver.updateLabel = function(text) { trace(text); };
trace(receiver.connect("preview"));
```

## См. также

[LocalConnection](LocalConnection.md) · [LocalConnection.send](LocalConnection.send.md) · [LocalConnection.close](LocalConnection.close.md) · [LocalConnection.domain](LocalConnection.domain.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CONNECTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LocalConnection.html#connect%28%29)
