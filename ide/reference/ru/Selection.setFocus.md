# Selection.setFocus

[English](../en/Selection.setFocus.md)

Передаёт фокус подходящему объекту на сцене или снимает текущий фокус. Поля ввода TextField принимают операции с кареткой и диапазоном.

## Синтаксис

```actionscript
setFocus(newFocus:Object):Boolean
```

## Параметры

- `newFocus` — Подходящий MovieClip, добавленный TextField для ввода, разрешимый путь или null для снятия фокуса. Для MovieClip нужны focusEnabled или поддерживаемый обработчик фокуса.

## Результат и поведение

Возвращает признак принятия запроса. При смене фокуса уведомляются прежний и новый объекты, затем подписчики.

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
Selection.setFocus(null);
```

## См. также

[Selection](Selection.md) · [Selection.getFocus](Selection.getFocus.md) · [Selection.setSelection](Selection.setSelection.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/INPUT_TEXT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html#setFocus%28%29)
