# MovieClip.beginFill

[English](../en/MovieClip.beginFill.md)

Выбирает сплошную заливку для следующих контуров. Вызовите перед рисованием замкнутой области или нескольких фигур.

## Синтаксис

```actionscript
clip.beginFill(rgb:Number, [alpha:Number = 100]):Void
```

## Параметры

- `rgb` — Цвет RGB в виде `0xRRGGBB`.
- `alpha` — Необязательная непрозрачность от 0 до 100 процентов. По умолчанию 100, значения за пределами ограничиваются.

## Результат и ошибки

Без возвращаемого значения. Меняет текущую заливку. Завершённые контуры сохраняют свои стили. После завершения фигуры вызовите `endFill`.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Нарисуйте синий прямоугольник и проверьте его правую границу. В Output появится `40`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.endFill](MovieClip.endFill.md) · [MovieClip.lineStyle](MovieClip.lineStyle.md) · [MovieClip.beginGradientFill](MovieClip.beginGradientFill.md) · [MovieClip.beginBitmapFill](MovieClip.beginBitmapFill.md) · [Реализация](../../../flashVM/src/standard/movieclip_pen_styles.inc#L8) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#beginFill%28%29)
