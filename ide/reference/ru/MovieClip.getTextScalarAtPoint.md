# MovieClip.getTextScalarAtPoint

[English](../en/MovieClip.getTextScalarAtPoint.md)

Преобразует мировую точку в предполагаемую позицию вставки в TextField на заданной глубине. Учитывает текущую раскладку и прокрутку.

## Синтаксис

```actionscript
parent.getTextScalarAtPoint(depth:Number, x:Number, y:Number):Number
```

## Параметры

- `depth` — Целая глубина непосредственного дочернего TextField.
- `x, y` — Конечные мировые координаты указателя или нужной точки в пикселях.

## Результат и ошибки

Возвращает индекс скаляра Unicode с нуля либо −1, если в слоте нет TextField или позицию определить не удалось. Сам курсор и выделение остаются прежними.

## Доступность

Расширение AVM1 FlashVM · FlashVM отдельно и в связке с DisVM.

## Пример

Передайте точку у левого края `Ready`. В журнале появится индекс вставки в скалярах. Для расчёта раскладки нужен доступный шрифт.

```actionscript
var label = _root.createTextField("caption", 12, 8, 8, 140, 24);
label.text = "Ready";
trace(_root.getTextScalarAtPoint(12, 10, 12));
```

[MovieClip](MovieClip.md) · [MovieClip.createTextField](MovieClip.createTextField.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [String.scalarCount](String.scalarCount.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_HOST_INPUT.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_text_hits.inc#L120)
