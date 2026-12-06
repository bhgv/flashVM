# MovieClip.getChildDepthAtPoint

[English](../en/MovieClip.getChildDepthAtPoint.md)

Выбирает передний видимый дочерний MovieClip по прямоугольным габаритам в мировых координатах. Подходит для выбора объектов в оконных инструментах FlashVM.

## Синтаксис

```actionscript
parent.getChildDepthAtPoint(x:Number, y:Number):Number
```

## Параметры

- `x, y` — Конечные мировые координаты в пикселях. Локальную точку при необходимости преобразуйте через `localToGlobal`.

## Результат и ошибки

Возвращает публичную глубину или undefined, когда подходящего ребёнка нет. Правая и нижняя границы не включаются. Анонимная графика и узлы TextField пропускаются. Клип можно получить через `getInstanceAtDepth`.

## Доступность

Расширение AVM1 FlashVM · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Поместите прямоугольник на глубину 10 и выберите точку внутри. В Output появится `10`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
trace(_root.getChildDepthAtPoint(12, 8));
```

[MovieClip](MovieClip.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [MovieClip.hitTest](MovieClip.hitTest.md) · [MovieClip.getTextScalarAtPoint](MovieClip.getTextScalarAtPoint.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_HOST_INPUT.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_text_hits.inc#L53)
