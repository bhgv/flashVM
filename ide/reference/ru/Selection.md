# Selection

[English](../en/Selection.md)

Читает и меняет фокус или выделение в активном TextField. Контекст отслеживает фокус, установленный скриптом и хостом.

## Синтаксис

```actionscript
Selection
```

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
Selection.setSelection(0, 5);
trace(Selection.getEndIndex()); // 5
```

## См. также

[Selection.getFocus](Selection.getFocus.md) · [Selection.setFocus](Selection.setFocus.md) · [Selection.setSelection](Selection.setSelection.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/INPUT_TEXT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html)
