# TextField.textColor

[English](../en/TextField.textColor.md)

Читает или задаёт основной цвет текста числом `0xRRGGBB`.

## Синтаксис

```actionscript
field.textColor:Number
```

## Результат и ошибки

Задайте RGB, чтобы перекрасить текст поля. Для цвета части текста используйте диапазон `setTextFormat`, для формата вставки — `setNewTextFormat`.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `3434393`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
field.textColor = 3434393;
trace(field.textColor);
```

[TextField](TextField.md) · [TextField.setTextFormat](TextField.setTextFormat.md) · [TextField.setNewTextFormat](TextField.setNewTextFormat.md) · [TextField.backgroundColor](TextField.backgroundColor.md) · [Руководство по реализации](../../../flashVM/doc/STANDARD_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2067) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#textColor)
