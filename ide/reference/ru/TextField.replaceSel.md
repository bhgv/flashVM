# TextField.replaceSel

[English](../en/TextField.replaceSel.md)

Заменяет текущее выделение или вставляет текст в позицию каретки при пустом выделении.

## Синтаксис

```actionscript
field.replaceSel(newText:String):Void
```

## Параметры

- `newText` — Строка Unicode для замены. Пустая строка удаляет выделение.

## Результат и ошибки

Без возвращаемого значения. Каретка оказывается за вставленным текстом. Программная правка использует настоящее выделение поля независимо от визуального предпросмотра выделения.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Задайте фокус размещённому полю ввода и выделите единицы UTF-16 с 0 по 2 перед заменой. В Output появится `Blue pen`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.type = "input";
field.text = "Red pen";
Selection.setFocus(field);
Selection.setSelection(0, 3);
field.replaceSel("Blue");
trace(field.text);
```

[TextField](TextField.md) · [TextField.replaceText](TextField.replaceText.md) · [TextField.setSelectionPreview](TextField.setSelectionPreview.md) · [Выделение и фокус](../../../flashVM/doc/SELECTION.ru.md) · [Руководство по реализации](../../../flashVM/doc/INPUT_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text_edit.cpp#L359) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#replaceSel%28%29)
