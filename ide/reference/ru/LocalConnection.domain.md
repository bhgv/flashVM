# LocalConnection.domain

[English](../en/LocalConnection.domain.md)

Читает домен, по которому разрешаются обычные имена каналов. Значение берётся из источника вызывающего ролика.

## Синтаксис

```actionscript
domain():String
```

## Результат и поведение

FlashVM использует родительские домены для имён каналов SWF 6 и точные имена узлов при контроле доступа, если хотя бы одна сторона использует SWF 7 или новее.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM поддерживает сообщения AMF0 в SWF 6–8. Помимо контекстов одного runtime, Linux-хост может включить обмен между процессами одного пользователя.

## Пример

```actionscript
var receiver = new LocalConnection();
trace(receiver.domain());
```

## См. также

[LocalConnection](LocalConnection.md) · [LocalConnection.connect](LocalConnection.connect.md) · [LocalConnection.send](LocalConnection.send.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CONNECTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LocalConnection.html#domain%28%29)
