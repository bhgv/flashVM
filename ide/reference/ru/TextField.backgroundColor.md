# TextField.backgroundColor

[English](../en/TextField.backgroundColor.md)

Цвет RGB для оформления поля, включаемого через `background`.

## Синтаксис

```actionscript
field.backgroundColor:Number
```

## Результат и ошибки

Запишите число вида `0xRRGGBB`. По умолчанию белый (16777215). Укажите `background = true`, чтобы показать фон.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `3434393`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.background = true;
field.backgroundColor = 3434393;
trace(field.backgroundColor);
```

[TextField](TextField.md) · [TextField.background](TextField.background.md) · [TextField.textColor](TextField.textColor.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2984) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#backgroundColor)
