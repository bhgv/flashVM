# NetStream.publish

[English](../en/NetStream.publish.md)

Открывает публикацию RTMP в установленной сессии. Перед отправкой данных дождитесь NetStream.Publish.Start.

## Синтаксис

```actionscript
publish(name:Object, [type:String]):Void
```

## Параметры

- `name` — Имя публикуемого потока. False завершает активную публикацию с сохранением соединения.
- `type` — Необязательный режим сервера live, record или append. По умолчанию live. Записью управляет сервер.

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
        outgoing.onStatus = function(info) { trace(info.code); };
        outgoing.publish("demo", "live");
    }
};
connection.connect("rtmp://127.0.0.1:19350/live");
```

## См. также

[NetStream](NetStream.md) · [NetStream.send](NetStream.send.md) · [NetStream.close](NetStream.close.md) · [NetStream.attachVideo](NetStream.attachVideo.md) · [NetStream.attachAudio](NetStream.attachAudio.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#publish%28%29)
