# NetStream.onStatus

[English](../en/NetStream.onStatus.md)

Получает сообщения о воспроизведении, перемещении, буферизации и публикации.

## Синтаксис

```actionscript
onStatus:Function
```

## Параметры

- `callback argument` — Объект статуса с code и level. Для некоторых кодов передаётся details.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM доставляет вызов на потоке владельца ролика при активном провайдере мультимедиа.

## Пример

Используйте SWF 7 или 8 и локальный файл demo.flv.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.onStatus = function(info) { trace(info.code); };
stream.play("demo.flv");
```

## См. также

[NetStream.play](NetStream.play.md) · [NetStream.seek](NetStream.seek.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#onStatus)
