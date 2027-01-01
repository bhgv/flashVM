# MovieClip.getDepth

[English](../en/MovieClip.getDepth.md)

Читает знаковый номер слота экземпляра у родителя. Большая глубина рисуется поверх меньшей в том же списке.

## Синтаксис

```actionscript
clip.getDepth():Number
```

## Результат и ошибки

Возвращает текущую публичную глубину. Глубина локальна родителю. При сравнении экземпляров проверьте также `_parent`.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Проверьте результат в Output. В журнале появится `10`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip.getDepth());
```

[MovieClip](MovieClip.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [MovieClip.swapDepths](MovieClip.swapDepths.md) · [MovieClip._parent](MovieClip._parent.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_DEPTHS.md) · [Реализация](../../../flashVM/src/standard/movieclip_sibling_depth.inc#L197) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#getDepth%28%29)
