# MovieClip.lineStyle

[English](../en/MovieClip.lineStyle.md)

Задаёт обводку для последующего рисования. Следующий вызов заменяет стиль обводки. Завершённые контуры сохраняют свой стиль.

## Синтаксис

```actionscript
clip.lineStyle([thickness:Number], [rgb:Number = 0], [alpha:Number = 100], [pixelHinting:Boolean = false], [noScale:String = "normal"], [capsStyle:String = "round"], [jointStyle:String = "round"], [miterLimit:Number = 3]):Void
```

## Параметры

- `thickness` — Ширина в пикселях, ограниченная диапазоном 0–255. Ноль рисует тонкую линию в один пиксель устройства. Пропущенное значение или undefined отключает обводку.
- `rgb` — Цвет `0xRRGGBB`, по умолчанию чёрный.
- `alpha` — Непрозрачность в процентах, ограниченная диапазоном 0–100. По умолчанию 100.
- `pixelHinting` — Параметр SWF 8 для привязки обводки к сетке пикселей. По умолчанию false.
- `noScale` — Режим масштабирования ширины SWF 8: `normal` по умолчанию, `none`, `horizontal` или `vertical`.
- `capsStyle` — Форма концов SWF 8: `round` по умолчанию, `none` или `square`.
- `jointStyle` — Форма стыка SWF 8: `round` по умолчанию, `bevel` или `miter`.
- `miterLimit` — Для `miter` ограничивает выступ угла в половинах ширины. Диапазон 1–255, по умолчанию 3. Остальные стыки игнорируют параметр.

## Результат и ошибки

Без возвращаемого значения. Неизвестные строки параметров SWF 8 и неконечные числа дают ошибку до применения новой обводки. SWF до версии 7 включительно использует первые три параметра. Расширенные параметры доступны с SWF 8.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Нарисуйте линию толщиной 4 пикселя, отключите обводку следующих контуров и проверьте геометрию отрезка. В Output появится `48`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.lineStyle(4, 3434393, 100, true, "normal", "square", "bevel");
clip.moveTo(8, 8);
clip.lineTo(48, 8);
clip.lineStyle();
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.lineGradientStyle](MovieClip.lineGradientStyle.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [MovieClip.getRect](MovieClip.getRect.md) · [MovieClip.lineTo](MovieClip.lineTo.md) · [Руководство по реализации](../../../flashVM/doc/SCRIPT_STROKE_STYLES.md) · [Реализация](../../../flashVM/src/standard/movieclip_pen_styles.inc#L121) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#lineStyle%28%29)
