# MovieClip.getNextHighestDepth

[English](../en/MovieClip.getNextHighestDepth.md)

Находит свободную глубину выше всех занятых неотрицательных позиций непосредственных детей.

## Синтаксис

```actionscript
parent.getNextHighestDepth():Number
```

## Результат и ошибки

Возвращает 0, если неотрицательные слоты пусты. Учитываются и статические объекты. Если занята глубина 1048575, вернётся 1048576. Для вставки выберите другой слот.

## Доступность

Классический Flash Player 7+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Проверьте результат в Output. В журнале появится `8`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.createEmptyMovieClip("layer", 7);
trace(clip.getNextHighestDepth());
```

[MovieClip](MovieClip.md) · [MovieClip.getDepth](MovieClip.getDepth.md) · [MovieClip.createEmptyMovieClip](MovieClip.createEmptyMovieClip.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_DEPTHS.md) · [Реализация](../../../flashVM/src/standard/movieclip_sibling_depth.inc#L208) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#getNextHighestDepth%28%29)
