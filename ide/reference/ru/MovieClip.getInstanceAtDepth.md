# MovieClip.getInstanceAtDepth

[English](../en/MovieClip.getInstanceAtDepth.md)

Находит экземпляр в списке непосредственных детей по публичной глубине.

## Синтаксис

```actionscript
parent.getInstanceAtDepth(depth:Number):Object
```

## Параметры

- `depth` — Целая глубина у этого родителя, от −16384 до 1048575 в FlashVM. Для динамической графики используйте неотрицательные глубины.

## Результат и ошибки

Возвращает доступный скрипту клип или поле либо undefined для пустого слота или анонимной статической графики. Дробные глубины и числа вне диапазона отклоняются.

## Доступность

Классический Flash Player 7+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Проверьте результат в Output. В журнале появится `panel`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var found = _root.getInstanceAtDepth(10);
trace(found._name);
```

[MovieClip](MovieClip.md) · [MovieClip.getDepth](MovieClip.getDepth.md) · [MovieClip.getNextHighestDepth](MovieClip.getNextHighestDepth.md) · [MovieClip.createTextField](MovieClip.createTextField.md) · [MovieClip.getChildDepthAtPoint](MovieClip.getChildDepthAtPoint.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_DEPTHS.md) · [Реализация](../../../flashVM/src/standard/movieclip_sibling_depth.inc#L246) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#getInstanceAtDepth%28%29)
