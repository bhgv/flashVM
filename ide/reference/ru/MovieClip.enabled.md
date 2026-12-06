# MovieClip.enabled

[English](../en/MovieClip.enabled.md)

Включает автоматическую обработку ввода клипом. По умолчанию true. Укажите false для видимого, но неактивного элемента.

## Синтаксис

```actionscript
clip.enabled:Boolean
```

## Результат и ошибки

Флаг влияет на обработку ввода независимо от отрисовки и воспроизведения. Чтобы также скрыть элемент, используйте `_visible`.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `false`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.enabled = false;
trace(clip.enabled);
```

[MovieClip](MovieClip.md) · [MovieClip._visible](MovieClip._visible.md) · [Реализация](../../../flashVM/src/standard/movieclip_control_input.cpp#L128) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#enabled)
