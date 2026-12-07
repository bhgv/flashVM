# NetStream.attachVideo

[English](../en/NetStream.attachVideo.md)

Выбирает разрешённую Camera для публикации RTMP. Для показа входящего потока вызовите attachVideo у поверхности Video.

## Синтаксис

```actionscript
attachVideo(theCamera:Camera, [snapshotMilliseconds:Number]):Void
```

## Параметры

- `theCamera` — Разрешённая Camera в этом контексте или null для отключения.
- `snapshotMilliseconds` — Интервал снимков классического Flash в миллисекундах. FlashVM использует доставку кадров в реальном времени.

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
        outgoing.attachVideo(Camera.get());
        outgoing.publish("demo", "live");
    }
};
connection.connect("rtmp://127.0.0.1:19350/live");
```

## См. также

[NetStream](NetStream.md) · [Camera.get](Camera.get.md) · [NetStream.publish](NetStream.publish.md) · [Video.attachVideo](Video.attachVideo.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#attachVideo%28%29)
