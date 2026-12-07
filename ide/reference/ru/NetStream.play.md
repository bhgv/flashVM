# NetStream.play

[English](../en/NetStream.play.md)

Начинает или заменяет загрузку. Локальное соединение ставит в очередь адрес FLV. В разрешённой сессии RTMP имя выбирает поток на сервере.

## Синтаксис

```actionscript
play(name:Object, [start:Number], [len:Number], [reset:Object]):Void
```

## Параметры

- `name` — Адрес FLV в локальном режиме или имя потока для RTMP.
- `start` — Параметр начала в классическом Flash. Во FlashVM используется форма play с одним аргументом.
- `len` — Параметр длительности в классическом Flash. В профиле FlashVM используйте seek или close.
- `reset` — Параметр сброса или плейлиста классического Flash. FlashVM заменяет предыдущий запрос.

## Результат и поведение

Проверяйте в onStatus события Play.Start, Play.StreamNotFound и Play.Failed. Очередь запроса сама по себе не подтверждает воспроизведение.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM воспроизводит FLV в SWF 7–8. Для постоянной сессии RTMP и публикации записи нужны провайдер хоста и разрешение приложения.

## Пример

Положите ScreenVideo FLV с именем demo.flv рядом с SWF и включите провайдер загрузки. Если пример показывает картинку, разместите Video с именем screen.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.onStatus = function(info) { trace(info.code); };
screen.attachVideo(stream);
stream.play("demo.flv");
```

## См. также

[NetStream](NetStream.md) · [NetStream.seek](NetStream.seek.md) · [Video.attachVideo](Video.attachVideo.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#play%28%29)
