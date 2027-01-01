# MovieClip._root

[English](../en/MovieClip._root.md)

Читает корень путей AVM1 для клипа. Поднимается по предкам до корня уровня или активной границы корня.

## Синтаксис

```actionscript
clip._root:MovieClip
```

## Результат и ошибки

Результат — ссылка на клип. Для подходящего загруженного содержимого на него влияет _lockroot. Для пересчёта физических координат сцены используйте методы преобразования точек.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `/`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._root._target);
```

[MovieClip](MovieClip.md) · [MovieClip._parent](MovieClip._parent.md) · [MovieClip._lockroot](MovieClip._lockroot.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [Реализация](../../../flashVM/src/standard/movieclip_display_names.inc#L29) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/global_props.html#_root)
