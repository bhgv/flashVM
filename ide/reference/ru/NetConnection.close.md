# NetConnection.close

[English](../en/NetConnection.close.md)

Закрывает соединение и отсекает его незавершённые операции. Приложение RTMP и связанные потоки освобождаются.

## Синтаксис

```actionscript
close():Void
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет локальное воспроизведение, AMF0 по HTTP/HTTPS и постоянную сессию RTMP при наличии провайдеров. Плеер в связке с DisVM использует службы своего хоста.

## Пример

```actionscript
var connection = new NetConnection();
connection.connect(null);
connection.close();
trace(connection.isConnected); // false
```

## См. также

[NetConnection](NetConnection.md) · [NetConnection.connect](NetConnection.connect.md) · [NetStream.close](NetStream.close.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_REMOTING.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html#close%28%29)
