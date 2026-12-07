# NetStream.close

[English](../en/NetStream.close.md)

Освобождает состояние загрузки и декодера либо завершает номер потока RTMP. NetConnection может остаться открытым.

## Синтаксис

```actionscript
close():Void
```

## Результат и поведение

Поздние ответы отбрасываются. Чтобы убрать оставшийся кадр, вызовите Video.clear.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM воспроизводит FLV в SWF 7–8. Для постоянной сессии RTMP и публикации записи нужны провайдер хоста и разрешение приложения.

## Пример

Положите ScreenVideo FLV с именем demo.flv рядом с SWF и включите провайдер загрузки. Если пример показывает картинку, разместите Video с именем screen.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.play("demo.flv");
stream.close();
```

## См. также

[NetStream](NetStream.md) · [NetConnection.close](NetConnection.close.md) · [Video.clear](Video.clear.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#close%28%29)
