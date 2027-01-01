# MovieClip._rotation

[English](../en/MovieClip._rotation.md)

Поворот клипа вокруг собственного начала координат, в градусах. При оси Y вниз положительный угол вращает по часовой стрелке.

## Синтаксис

```actionscript
clip._rotation:Number
```

## Результат и ошибки

Начальный угол равен 0. Допускаются дробные градусы. Сохранённый центр вращения фигуры становится её точкой регистрации в экспортированном SWF. Поворот входит в локальную матрицу и меняет ограничивающий прямоугольник в координатах родителя.

## Доступность

Классический Flash Player 4+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `90`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._rotation = 90;
trace(clip._rotation);
```

[MovieClip](MovieClip.md) · [MovieClip.transform](MovieClip.transform.md) · [MovieClip._width](MovieClip._width.md) · [Реализация](../../../flashVM/src/standard/movieclip_local_transform.inc#L36) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_rotation)
