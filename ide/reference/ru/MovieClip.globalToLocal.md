# MovieClip.globalToLocal

[English](../en/MovieClip.globalToLocal.md)

Переводит точку со сцены в локальные координаты клипа. Преобразование учитывает физическую иерархию отображения.

## Синтаксис

```actionscript
clip.globalToLocal(point:Object):Void
```

## Параметры

- `point` — Объект с числовыми `x` и `y` в пикселях сцены. Передайте Point или объект с доступными для записи полями.

## Результат и ошибки

Без возвращаемого значения. Выходные локальные координаты записываются в исходный объект. Для обратного преобразования нужна невырожденная матрица.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Перенесите клип на 30 пикселей и преобразуйте точку. В Output появится `5`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._x = 30;
var point = [];
point.x = 35;
point.y = 6;
clip.globalToLocal(point);
trace(point.x);
```

[MovieClip](MovieClip.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [MovieClip._x](MovieClip._x.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [Руководство по реализации](../../../flashVM/doc/CLIP_POINT_SERVICE.md) · [Реализация](../../../flashVM/src/standard/movieclip_global_local.cpp#L8) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#globalToLocal%28%29)
