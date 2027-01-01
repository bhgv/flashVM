# MovieClip._alpha

[English](../en/MovieClip._alpha.md)

Непрозрачность задана в процентах. Новый клип имеет значение 100. При отрисовке FlashVM учитывает также цвет и непрозрачность родительских объектов.

## Синтаксис

```actionscript
clip._alpha:Number
```

## Результат и ошибки

Задайте 0 для прозрачности или 100 для полной непрозрачности. Проверки попадания могут находить такой клип. Для управления выбором используйте видимость или настройки ввода.

## Доступность

Классический Flash Player 4+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `50`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._alpha = 50;
trace(clip._alpha);
```

[MovieClip](MovieClip.md) · [MovieClip._visible](MovieClip._visible.md) · [Реализация](../../../flashVM/src/standard/movieclip_inherited_paint.inc#L31) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_alpha)
