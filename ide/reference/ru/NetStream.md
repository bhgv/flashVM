# NetStream

[English](../en/NetStream.md)

Хранит состояние воспроизведения или публикации на NetConnection. Чтобы вывести изображение, подключите поток к размещённому Video.

## Синтаксис

```actionscript
NetStream(connection:NetConnection)
```

## Параметры

- `connection` — NetConnection из текущего контекста. Локальное соединение используется для файлов FLV, принятое приложение RTMP — для постоянного воспроизведения или публикации.

![Загрузка FLV и вывод кадров через NetConnection, NetStream и Video](../images/avm1-flv-route.svg)

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM воспроизводит FLV в SWF 7–8. Для постоянной сессии RTMP и публикации записи нужны провайдер хоста и разрешение приложения.

## Пример

Положите ScreenVideo FLV с именем demo.flv рядом с SWF и включите провайдер загрузки. Если пример показывает картинку, разместите Video с именем screen.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
screen.attachVideo(stream);
stream.play("demo.flv");
```

## См. также

[NetConnection.connect](NetConnection.connect.md) · [NetStream.play](NetStream.play.md) · [NetStream.publish](NetStream.publish.md) · [Video.attachVideo](Video.attachVideo.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html)
