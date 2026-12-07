# NetStream.onMetaData

[English](../en/NetStream.onMetaData.md)

Читает первый распознанный объект метаданных AMF0, когда плеер готов продвигать поток.

## Синтаксис

```actionscript
onMetaData:Function
```

## Параметры

- `callback argument` — Объект метаданных AMF0 или массив ECMA. Его поля зависят от средства авторинга.

## Результат и поведение

Читайте метаданные на потоке владельца. В SWF 8 возврат к нулю может повторить доступные начальные метаданные.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM доставляет вызов на потоке владельца ролика при активном провайдере мультимедиа.

## Пример

Используйте FLV с тегом метаданных AMF0 в начале.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.onMetaData = function(info) { trace(info.duration); };
stream.play("demo.flv");
```

## См. также

[NetStream.play](NetStream.play.md) · [NetStream.time](NetStream.time.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#onMetaData)
