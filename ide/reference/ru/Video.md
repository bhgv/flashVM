# Video

[English](../en/Video.md)

Отображает импортированный видеосимвол, декодированный NetStream или разрешённую Camera. Положение и размер на сцене задаёт прямоугольник символа, размер кадра относится к источнику.

## Синтаксис

```actionscript
Video
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Оба плеера используют отображение и декодеры SWF во FlashVM. Дополнительные кодеки MEDIA, камеры и провайдеры потоков зависят от хоста.

## Пример

Перед запуском разместите созданный в редакторе Video с именем screen на той же шкале времени.

```actionscript
screen._width = 320;
screen._height = 240;
trace(screen.width);
```

## См. также

[Video._width](Video._width.md) · [Video.attachVideo](Video.attachVideo.md) · [Video.clear](Video.clear.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_VIDEO.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Video.html)
