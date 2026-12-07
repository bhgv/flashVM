# NetStream.attachAudio

[English](../en/NetStream.attachAudio.md)

Выбирает разрешённую Microphone для публикации RTMP. Подключите микрофон до публикации. Null отключает звук и удаляет ожидающие транспортные данные звука.

## Синтаксис

```actionscript
attachAudio(theMicrophone:Microphone):Void
```

## Параметры

- `theMicrophone` — Разрешённый Microphone из этого контекста или null для отключения.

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
        outgoing.attachAudio(Microphone.get());
        outgoing.publish("demo", "live");
    }
};
connection.connect("rtmp://127.0.0.1:19350/live");
```

## См. также

[NetStream](NetStream.md) · [Microphone.get](Microphone.get.md) · [NetStream.publish](NetStream.publish.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#attachAudio%28%29)
