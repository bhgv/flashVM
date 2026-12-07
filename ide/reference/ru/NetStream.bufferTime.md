# NetStream.bufferTime

[English](../en/NetStream.bufferTime.md)

Читает запрошенную длительность буфера в секундах. Начальная настройка — 0,1 с.

## Синтаксис

```actionscript
bufferTime:Number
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
stream.onStatus = function(info) { trace(stream.bufferTime); };
stream.play("demo.flv");
```

## См. также

[NetStream](NetStream.md) · [NetStream.setBufferTime](NetStream.setBufferTime.md) · [NetStream.bufferLength](NetStream.bufferLength.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#bufferTime)
