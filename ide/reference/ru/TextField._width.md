# TextField._width

[English](../en/TextField._width.md)

Задаёт или читает ширину внешней рамки поля в пикселях с учётом внутренних отступов.

## Синтаксис

```actionscript
field._width:Number
```

## Результат и ошибки

Значение должно быть конечным и лежать в диапазоне от 0 до 1000000. При автоподборе ширину поля может определять раскладка. Изменение видимой области может переразместить текст или изменить пределы прокрутки.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `60`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._width = 60;
trace(field._width);
```

[TextField](TextField.md) · [TextField.textWidth](TextField.textWidth.md) · [TextField.autoSize](TextField.autoSize.md) · [TextField.wordWrap](TextField.wordWrap.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_AUTOSIZE.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2456) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#_width)
