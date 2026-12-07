# Selection.setSelection

[English](../en/Selection.setSelection.md)

Выделяет диапазон в активном TextField. При одинаковых смещениях ставит каретку в указанное место.

## Синтаксис

```actionscript
setSelection(beginIndex:Number, endIndex:Number):Void
```

## Параметры

- `beginIndex` — Начальное смещение в единицах UTF-16 от 0.
- `endIndex` — Конечное смещение в единицах UTF-16. Символ в конечной позиции не входит в диапазон.

## Результат и поведение

Плеер ограничивает смещения длиной поля и учитывает границы скаляров Unicode. Выделение относится к полю с фокусом.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Хост SDL предоставляет Selection в SWF 6–8. Оба плеера хранят фокус и выделение в собственном контексте.

## Пример

Нужен добавленный на сцену TextField для ввода. Пример создаёт его в корневом клипе.

```actionscript
_root.createTextField("sample", 1, 0, 0, 180, 22);
var field = _root.sample;
field.type = "input";
field.text = "FlashVM";
Selection.setFocus(field);
Selection.setSelection(1, 4);
trace(Selection.getBeginIndex()); // 1
```

## См. также

[Selection](Selection.md) · [Selection.getBeginIndex](Selection.getBeginIndex.md) · [Selection.getEndIndex](Selection.getEndIndex.md) · [Selection.getCaretIndex](Selection.getCaretIndex.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/INPUT_TEXT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html#setSelection%28%29)
