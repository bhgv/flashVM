# MovieClip.startDrag

[English](../en/MovieClip.startDrag.md)

Привязывает движение клипа к указателю. В контексте одновременно действует одно перетаскивание.

## Синтаксис

```actionscript
clip.startDrag([lockCenter:Boolean = false], [left:Number], [top:Number], [right:Number], [bottom:Number]):Void
```

## Параметры

- `lockCenter` — True помещает начало координат клипа под указатель. False по умолчанию сохраняет начальное смещение.
- `left, top, right, bottom` — Необязательный ограничивающий прямоугольник в локальных пикселях родителя. Задайте все четыре границы или пропустите все для свободного движения.

## Результат и ошибки

Без возвращаемого значения. Заменяет прежнюю цель перетаскивания. Положение обновляется при обработке ввода проигрывателем. При отпускании или отмене вызовите `stopDrag`.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите ролик в окне и двигайте указатель. Панель следует за ним в пределах прямоугольника родителя. В интерактивном ролике вызовите `clip.stopDrag()` из обработчика отпускания.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
clip.startDrag(false, 0, 0, 200, 120);
```

[MovieClip](MovieClip.md) · [MovieClip.stopDrag](MovieClip.stopDrag.md) · [MovieClip._xmouse](MovieClip._xmouse.md) · [MovieClip.globalToLocal](MovieClip.globalToLocal.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_DRAG.md) · [Реализация](../../../flashVM/src/standard/movieclip_start_drag.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#startDrag%28%29)
