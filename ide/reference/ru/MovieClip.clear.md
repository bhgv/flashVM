# MovieClip.clear

[English](../en/MovieClip.clear.md)

Стирает контуры, нарисованные скриптом, и сбрасывает стили и перо.

## Синтаксис

```actionscript
clip.clear():Void
```

## Результат и ошибки

Без возвращаемого значения. Потомки, прикреплённые растры и объекты таймлайна сохраняют свои слоты. Чтобы убрать потомка, вызовите его метод удаления или замените объект на этой глубине.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Залейте прямоугольник и очистите клип. У пустого клипа нулевая ширина. В Output появится `0`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
clip.clear();
trace(clip._width);
```

[MovieClip](MovieClip.md) · [MovieClip.beginFill](MovieClip.beginFill.md) · [MovieClip.lineStyle](MovieClip.lineStyle.md) · [MovieClip.removeMovieClip](MovieClip.removeMovieClip.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [Реализация](../../../flashVM/src/standard/movieclip_pen_commands.inc#L272) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#clear%28%29)
