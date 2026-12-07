# Video._height

[English](../en/Video._height.md)

Читает или задаёт высоту отрисовки в пикселях сцены. Её задаёт прямоугольник символа даже при отсутствии кадра.

## Синтаксис

```actionscript
_height:Number
```

## Доступность

- В классическом Flash Player 8 свойство предназначено для чтения. FlashVM также поддерживает изменение размера.
- Оба плеера используют отображение и декодеры SWF во FlashVM. Дополнительные кодеки MEDIA, камеры и провайдеры потоков зависят от хоста.

## Пример

Перед запуском разместите созданный в редакторе Video с именем screen на той же шкале времени.

```actionscript
screen._height = 240;
trace(screen._height);
```

## См. также

[Video](Video.md) · [Video._width](Video._width.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_VIDEO.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#_height)
