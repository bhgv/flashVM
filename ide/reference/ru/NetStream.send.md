# NetStream.send

[English](../en/NetStream.send.md)

Публикует именованное сообщение AMF0 в активном потоке RTMP. Так можно передать отметку вместе со звуком или видео.

## Синтаксис

```actionscript
send(handlerName:String, [...optionalArgs]):Void
```

## Параметры

- `handlerName` — Имя сообщения, интерпретируемое принимающим приложением.
- `optionalArgs` — Необязательные позиционные значения, совместимые с AMF0.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM воспроизводит FLV в SWF 7–8. Для постоянной сессии RTMP и публикации записи нужны провайдер хоста и разрешение приложения.

## Пример

Запустите SWF 8 с разрешённым локальным приложением RTMP, провайдером сеансов и доступом к устройству для записи. Укажите адрес своего приложения вместо адреса loopback.

```actionscript
var connection = new NetConnection();
var outgoing = null;
connection.onStatus = function(info) {
    if (!info.code.indexOf("NetConnection.Connect.Success")) {
        outgoing = new NetStream(connection);
        outgoing.onStatus = function(report) { if (!report.code.indexOf("NetStream.Publish.Start")) { outgoing.send("ready", "demo"); } };
        outgoing.publish("demo", "live");
    }
};
connection.connect("rtmp://127.0.0.1:19350/live");
```

## См. также

[NetStream](NetStream.md) · [NetStream.publish](NetStream.publish.md) · [NetConnection.call](NetConnection.call.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#send%28%29)
