# NetStream.time

[English](../en/NetStream.time.md)

Читает зафиксированную позицию воспроизведения в секундах. Она увеличивается при опросе владельцем и может оставаться прежней на паузе или при буферизации.

## Синтаксис

```actionscript
time:Number
```

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM воспроизводит FLV в SWF 7–8. Для постоянной сессии RTMP и публикации записи нужны провайдер хоста и разрешение приложения.

## Пример

Положите ScreenVideo FLV с именем demo.flv рядом с SWF и включите провайдер загрузки. Если пример показывает картинку, разместите Video с именем screen.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.onStatus = function(info) { trace(stream.time); };
stream.play("demo.flv");
```

## См. также

[NetStream](NetStream.md) · [NetStream.pause](NetStream.pause.md) · [NetStream.seek](NetStream.seek.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#time)
