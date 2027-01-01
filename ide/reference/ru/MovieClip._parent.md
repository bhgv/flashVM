# MovieClip._parent

[English](../en/MovieClip._parent.md)

Читает ближайший родительский клип, который использует AVM1 при разрешении путей. Возвращает непосредственный контейнер при любой глубине вложенности.

## Синтаксис

```actionscript
clip._parent:MovieClip
```

## Результат и ошибки

Свойство доступно для чтения. У корня загруженного уровня родителя нет, чтение даёт undefined.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `/`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._parent._target);
```

[MovieClip](MovieClip.md) · [MovieClip._root](MovieClip._root.md) · [MovieClip._target](MovieClip._target.md) · [Реализация](../../../flashVM/src/standard/movieclip_display_names.inc#L8) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_parent)
