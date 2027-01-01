# MovieClip._lockroot

[English](../en/MovieClip._lockroot.md)

Управляет границей корня AVM1 у подходящего загруженного содержимого. Используйте её для внешнего ролика, абсолютные ссылки которого должны начинаться внутри его клипа.

## Синтаксис

```actionscript
clip._lockroot:Boolean
```

## Результат и ошибки

Укажите true, чтобы задать границу, или false, чтобы убрать её. Изменится разрешение корня скрипта. Физические родители и преобразования сохранятся.

## Доступность

Классический Flash Player 7+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `true`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._lockroot = true;
trace(clip._lockroot);
```

[MovieClip](MovieClip.md) · [MovieClip._root](MovieClip._root.md) · [MovieClip.globalToLocal](MovieClip.globalToLocal.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_LOCKROOT.md) · [Реализация](../../../flashVM/src/standard/movieclip_prototype_entry.inc#L83) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_lockroot)
