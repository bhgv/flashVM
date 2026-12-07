# Video.attachVideo

[English](../en/Video.attachVideo.md)

Подключает кадры NetStream или разрешённой Camera. Значение null отключает прежний источник и очищает область вывода.

## Синтаксис

```actionscript
attachVideo(source:Object):Void
```

## Параметры

- `source` — NetStream, Camera из того же контекста или null.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Оба плеера используют отображение и декодеры SWF во FlashVM. Дополнительные кодеки MEDIA, камеры и провайдеры потоков зависят от хоста.

## Пример

Разместите Video с именем screen на шкале времени и разрешите камеру. Для файла или потока RTMP передайте NetStream.

```actionscript
var camera = Camera.get();
if (camera) { screen.attachVideo(camera); }
```

## См. также

[Video](Video.md) · [Video.clear](Video.clear.md) · [Camera.get](Camera.get.md) · [NetStream.play](NetStream.play.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_VIDEO.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#attachVideo%28%29)
