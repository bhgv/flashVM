# Selection.getFocus

[English](../en/Selection.getFocus.md)

Возвращает путь к объекту в фокусе, например _level0.sample.

## Синтаксис

```actionscript
getFocus():String
```

## Результат и поведение

Возвращает null при отсутствии фокуса или после удаления объекта со сцены. Возвращаемое значение — путь.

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
trace(Selection.getFocus());
```

## См. также

[Selection](Selection.md) · [Selection.setFocus](Selection.setFocus.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/INPUT_TEXT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html#getFocus%28%29)
