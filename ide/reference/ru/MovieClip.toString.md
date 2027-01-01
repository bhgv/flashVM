# MovieClip.toString

[English](../en/MovieClip.toString.md)

Читает путь к клипу с точками. Он содержит номер уровня и имена дочерних клипов на пути к экземпляру.

## Синтаксис

```actionscript
clip.toString():String
```

## Результат и ошибки

Возвращает строку, например `_level0.panel`. Встроенный путь использует имена из списка отображения. Для пути со слешами читайте `_target`.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Проверьте результат в Output. В журнале появится `_level0.panel`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip.toString());
```

[MovieClip](MovieClip.md) · [MovieClip._target](MovieClip._target.md) · [MovieClip._root](MovieClip._root.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_PATHS.md) · [Реализация](../../../flashVM/src/standard/movieclip_display_names.inc#L185)
