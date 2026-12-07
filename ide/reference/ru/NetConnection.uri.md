# NetConnection.uri

[English](../en/NetConnection.uri.md)

Читает адрес, записанный для соединения. Для локального соединения значение равно null.

## Синтаксис

```actionscript
uri:String
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет локальное воспроизведение, AMF0 по HTTP/HTTPS и постоянную сессию RTMP при наличии провайдеров. Плеер в связке с DisVM использует службы своего хоста.

## Пример

```actionscript
var connection = new NetConnection();
connection.connect(null);
trace(connection.uri); // null
```

## См. также

[NetConnection](NetConnection.md) · [NetConnection.connect](NetConnection.connect.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_REMOTING.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html#uri)
