# Selection.getBeginIndex

[English](../en/Selection.getBeginIndex.md)

Читает начальная позиция нормализованного выделения как смещение UTF-16 от нуля в активном поле.

## Синтаксис

```actionscript
getBeginIndex():Number
```

## Результат и поведение

Возвращает −1, если ни одно поле ввода не в фокусе.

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

[Selection](Selection.md) · [Selection.setSelection](Selection.setSelection.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/INPUT_TEXT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html#getBeginIndex%28%29)
