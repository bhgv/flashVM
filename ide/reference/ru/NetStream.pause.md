# NetStream.pause

[English](../en/NetStream.pause.md)

Останавливает или возобновляет продвижение текущей позиции. При пропуске флага переключает состояние. При паузе текущий кадр может остаться на Video.

## Синтаксис

```actionscript
pause([flag:Boolean]):Void
```

## Параметры

- `flag` — True ставит на паузу, false возобновляет, пропуск переключает.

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
stream.pause(true);
stream.pause(false);
```

## См. также

[NetStream](NetStream.md) · [NetStream.time](NetStream.time.md) · [NetStream.seek](NetStream.seek.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#pause%28%29)
