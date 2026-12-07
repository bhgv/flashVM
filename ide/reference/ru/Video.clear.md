# Video.clear

[English](../en/Video.clear.md)

Очищает показанный кадр, сохраняя преобразование, позицию воспроизведения и размер последнего декодированного кадра.

## Синтаксис

```actionscript
clear():Void
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Оба плеера используют отображение и декодеры SWF во FlashVM. Дополнительные кодеки MEDIA, камеры и провайдеры потоков зависят от хоста.

## Пример

Перед запуском разместите созданный в редакторе Video с именем screen на той же шкале времени.

```actionscript
screen.clear();
trace(screen._width);
```

## См. также

[Video](Video.md) · [Video.attachVideo](Video.attachVideo.md) · [NetStream.pause](NetStream.pause.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_VIDEO.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#clear%28%29)
