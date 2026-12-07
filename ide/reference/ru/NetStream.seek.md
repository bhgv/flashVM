# NetStream.seek

[English](../en/NetStream.seek.md)

Ставит в очередь новую позицию воспроизведения на предыдущем ключевом кадре. Запрос работает и во время паузы.

## Синтаксис

```actionscript
seek(offset:Number):Void
```

## Параметры

- `offset` — Запрошенная позиция воспроизведения в секундах.

## Результат и поведение

SWF 8 сообщает NetStream.Seek.Notify до фиксации позиции и кадра. При успешном переходе SWF 7 сообщение отсутствует. Неверная позиция может вызвать NetStream.Seek.InvalidTime.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM воспроизводит FLV в SWF 7–8. Для постоянной сессии RTMP и публикации записи нужны провайдер хоста и разрешение приложения.

## Пример

Положите ScreenVideo FLV с именем demo.flv рядом с SWF и включите провайдер загрузки. Если пример показывает картинку, разместите Video с именем screen.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.onStatus = function(info) { if (!info.code.indexOf("NetStream.Play.Start")) { stream.seek(2); } };
stream.play("demo.flv");
```

## См. также

[NetStream](NetStream.md) · [NetStream.time](NetStream.time.md) · [NetStream.pause](NetStream.pause.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#seek%28%29)
