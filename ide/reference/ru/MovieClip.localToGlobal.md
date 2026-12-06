# MovieClip.localToGlobal

[English](../en/MovieClip.localToGlobal.md)

Переводит точку из локальных координат клипа в координаты сцены. Преобразование учитывает физическую иерархию отображения.

## Синтаксис

```actionscript
clip.localToGlobal(point:Object):Void
```

## Параметры

- `point` — Объект с числовыми `x` и `y` в локальных пикселях клипа. Передайте Point или объект с доступными для записи полями.

## Результат и ошибки

Без возвращаемого значения. Выходные координаты сцены записываются в исходный объект. При вычислении учитываются матрицы предков.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Перенесите клип на 30 пикселей и преобразуйте точку. В Output появится `35`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._x = 30;
var point = [];
point.x = 5;
point.y = 6;
clip.localToGlobal(point);
trace(point.x);
```

[MovieClip](MovieClip.md) · [MovieClip.globalToLocal](MovieClip.globalToLocal.md) · [MovieClip._x](MovieClip._x.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [Руководство по реализации](../../../flashVM/doc/CLIP_POINT_SERVICE.md) · [Реализация](../../../flashVM/src/standard/movieclip_local_global.cpp#L8) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#localToGlobal%28%29)
