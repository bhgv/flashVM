# MovieClip.hitTest

[English](../en/MovieClip.hitTest.md)

Проверяет пересечение с другим клипом или попадание точки. В первом случае сравниваются габариты. Для точки можно проверить геометрию фигуры.

## Синтаксис

```actionscript
clip.hitTest(target:Object):Boolean
clip.hitTest(x:Number, y:Number, [shapeFlag:Boolean = false]):Boolean
```

## Параметры

- `target` — Ссылка на клип или разрешаемый путь к клипу в загруженном SWF.
- `x, y` — Точка в пикселях эффективного корневого таймлайна получателя в загруженном SWF. У нативного объекта без загруженного SWF используйте мировые пиксели.
- `shapeFlag` — False по умолчанию проверяет габариты. True проверяет поддерживаемые фигуры и применимые маски.

## Результат и ошибки

Возвращает true при попадании, иначе false. В загруженном SWF неразрешённая цель также даёт false. Для проверки пересечения передайте другой клип, для выбора переднего ребёнка по габаритам используйте `getChildDepthAtPoint`.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Сдвиньте прямоугольник вправо на 50 пикселей. В Output будет `true` для первой точки и `false` для второй.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
clip._x = 50;
trace(clip.hitTest(55, 10, true));
trace(clip.hitTest(25, 10, true));
```

[MovieClip](MovieClip.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [MovieClip.setMask](MovieClip.setMask.md) · [MovieClip.getChildDepthAtPoint](MovieClip.getChildDepthAtPoint.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_HIT_ROOT_COORDINATES.md) · [Реализация](../../../flashVM/src/standard/movieclip_shape_query.inc#L15) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#hitTest%28%29)
