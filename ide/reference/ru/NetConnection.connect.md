# NetConnection.connect

[English](../en/NetConnection.connect.md)

Выбирает локальный режим, HTTP-шлюз или приложение RTMP. При RTMP дождитесь статуса успешного соединения перед работой с потоком.

## Синтаксис

```actionscript
connect(targetURI:String):Boolean
```

## Параметры

- `targetURI` — Null выбирает локальное воспроизведение. Для HTTP AMF0 укажите абсолютный URI шлюза, для постоянной сессии — разрешённый URI приложения RTMP.

## Результат и поведение

Возвращает признак принятия режима. HTTP Remoting регистрирует шлюз для отдельных запросов, поэтому isConnected сохраняет false.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет локальное воспроизведение, AMF0 по HTTP/HTTPS и постоянную сессию RTMP при наличии провайдеров. Плеер в связке с DisVM использует службы своего хоста.

## Пример

```actionscript
var connection = new NetConnection();
connection.onStatus = function(info) { trace(info.code); };
trace(connection.connect(null));
```

## См. также

[NetConnection](NetConnection.md) · [NetConnection.isConnected](NetConnection.isConnected.md) · [NetConnection.uri](NetConnection.uri.md) · [NetStream.play](NetStream.play.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_REMOTING.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html#connect%28%29)
