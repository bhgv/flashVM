# MovieClip.endFill

[English](../en/MovieClip.endFill.md)

Завершает текущий контур с заливкой и сбрасывает активную заливку.

## Синтаксис

```actionscript
clip.endFill():Void
```

## Результат и ошибки

Без возвращаемого значения. Заливка покрывает область, которая замыкается обратным ребром к началу. Следующие контуры сохраняют текущую обводку. Ранее залитые фигуры остаются видимыми.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Проверьте точку внутри области после завершения заливки. В Output появится `true`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
trace(clip.hitTest(10, 10, true));
```

[MovieClip](MovieClip.md) · [MovieClip.beginFill](MovieClip.beginFill.md) · [MovieClip.beginGradientFill](MovieClip.beginGradientFill.md) · [MovieClip.lineStyle](MovieClip.lineStyle.md) · [MovieClip.clear](MovieClip.clear.md) · [Реализация](../../../flashVM/src/standard/movieclip_pen_styles.inc#L38) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#endFill%28%29)
