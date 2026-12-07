# NetConnection.isConnected

[English](../en/NetConnection.isConnected.md)

Читает, открыто ли локальное соединение или установлена сессия RTMP. Регистрация HTTP-шлюза оставляет false.

## Синтаксис

```actionscript
isConnected:Boolean
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет локальное воспроизведение, AMF0 по HTTP/HTTPS и постоянную сессию RTMP при наличии провайдеров. Плеер в связке с DisVM использует службы своего хоста.

## Пример

```actionscript
var connection = new NetConnection();
connection.connect(null);
trace(connection.isConnected); // true
```

## См. также

[NetConnection](NetConnection.md) · [NetConnection.connect](NetConnection.connect.md) · [NetConnection.uri](NetConnection.uri.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_REMOTING.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html#isConnected)
