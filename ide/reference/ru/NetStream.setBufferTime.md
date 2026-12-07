# NetStream.setBufferTime

[English](../en/NetStream.setBufferTime.md)

Задаёт объём запаса времени в буфере перед началом или возобновлением поступательного воспроизведения.

## Синтаксис

```actionscript
setBufferTime(bufferTime:Number):Void
```

## Параметры

- `bufferTime` — Запрошенный запас времени в секундах. Исходное значение 0,1.

## Результат и поведение

После получения полного ответа плеер может сразу воспроизводить доступные данные. Фактическую длительность буфера показывает bufferLength.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM воспроизводит FLV в SWF 7–8. Для постоянной сессии RTMP и публикации записи нужны провайдер хоста и разрешение приложения.

## Пример

Положите ScreenVideo FLV с именем demo.flv рядом с SWF и включите провайдер загрузки. Если пример показывает картинку, разместите Video с именем screen.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.setBufferTime(1);
stream.play("demo.flv");
```

## См. также

[NetStream](NetStream.md) · [NetStream.bufferTime](NetStream.bufferTime.md) · [NetStream.bufferLength](NetStream.bufferLength.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#setBufferTime%28%29)
