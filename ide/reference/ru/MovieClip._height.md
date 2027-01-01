# MovieClip._height

[English](../en/MovieClip._height.md)

Размер отрисовываемого содержимого по вертикали в пикселях родителя. Учитывает рисунок, загруженные изображения, потомков и собственные масштаб и поворот клипа.

## Синтаксис

```actionscript
clip._height:Number
```

## Результат и ошибки

Пустой клип даёт 0. Конечный размер меняет масштаб по правилам преобразования клипа. Null, undefined и NaN сохраняют масштаб.

## Доступность

Классический Flash Player 4+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `60`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
clip._height = 60;
trace(clip._height);
```

[MovieClip](MovieClip.md) · [MovieClip._width](MovieClip._width.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [MovieClip._yscale](MovieClip._yscale.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_NAMED_PROPERTIES.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_sizing.inc#L15) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_height)
