# NetConnection

[English](../en/NetConnection.md)

Выбирает транспорт для NetStream или удалённого сервиса AMF0. Локальное соединение с null используется для загрузки FLV.

## Синтаксис

```actionscript
NetConnection()
```

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM предоставляет локальное воспроизведение, AMF0 по HTTP/HTTPS и постоянную сессию RTMP при наличии провайдеров. Плеер в связке с DisVM использует службы своего хоста.

## Пример

```actionscript
var connection = new NetConnection();
connection.connect(null);
trace(connection.isConnected);
```

## См. также

[NetConnection.connect](NetConnection.connect.md) · [NetConnection.call](NetConnection.call.md) · [NetStream](NetStream.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_REMOTING.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html)
