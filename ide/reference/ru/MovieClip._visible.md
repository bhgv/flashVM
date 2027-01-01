# MovieClip._visible

[English](../en/MovieClip._visible.md)

Управляет видимостью клипа и его потомков. Новый клип виден. Таймлайн скрытого клипа может продолжать работу.

## Синтаксис

```actionscript
clip._visible:Boolean
```

## Результат и ошибки

Укажите false, чтобы скрыть клип, или true, чтобы показать. Скрытый клип-маска может продолжать ограничивать видимую область.

## Доступность

Классический Flash Player 4+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `false`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._visible = false;
trace(clip._visible);
```

[MovieClip](MovieClip.md) · [MovieClip._alpha](MovieClip._alpha.md) · [MovieClip.setMask](MovieClip.setMask.md) · [Реализация](../../../flashVM/src/standard/movieclip_factory.inc#L275) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_visible)
