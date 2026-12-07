# Video._width

[English](../en/Video._width.md)

Читает или задаёт ширину отрисовки в пикселях сцены. Масштаб прямоугольника сохраняет размер декодированного кадра.

## Синтаксис

```actionscript
_width:Number
```

## Доступность

- В классическом Flash Player 8 свойство предназначено для чтения. FlashVM также поддерживает изменение размера.
- Оба плеера используют отображение и декодеры SWF во FlashVM. Дополнительные кодеки MEDIA, камеры и провайдеры потоков зависят от хоста.

## Пример

Перед запуском разместите созданный в редакторе Video с именем screen на той же шкале времени.

```actionscript
screen._width = 320;
trace(screen._width);
```

## См. также

[Video](Video.md) · [Video._height](Video._height.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_VIDEO.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#_width)
