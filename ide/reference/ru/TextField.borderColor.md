# TextField.borderColor

[English](../en/TextField.borderColor.md)

Цвет RGB для оформления поля, включаемого через `border`.

## Синтаксис

```actionscript
field.borderColor:Number
```

## Результат и ошибки

Запишите число вида `0xRRGGBB`. По умолчанию чёрный (0). Укажите `border = true`, чтобы показать обводку.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `3434393`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.border = true;
field.borderColor = 3434393;
trace(field.borderColor);
```

[TextField](TextField.md) · [TextField.border](TextField.border.md) · [TextField.textColor](TextField.textColor.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2984) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#borderColor)
