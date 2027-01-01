# MovieClip._target

[English](../en/MovieClip._target.md)

Читает текущий путь со слешами в уровне клипа. У корня это `/`, у клипа `panel` в корне — `/panel`.

## Синтаксис

```actionscript
clip._target:String
```

## Результат и ошибки

Свойство доступно для чтения. Путь зависит от имён экземпляров. При перемещении и сравнении объектов держите ссылку на клип.

## Доступность

Классический Flash Player 4+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `/panel`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._target);
```

[MovieClip](MovieClip.md) · [MovieClip._name](MovieClip._name.md) · [MovieClip.toString](MovieClip.toString.md) · [Реализация](../../../flashVM/src/standard/movieclip_display_names.inc#L178) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_target)
