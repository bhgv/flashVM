# TextField.textWidth

[English](../en/TextField.textWidth.md)

Читает измеренную ширину текста в пикселях. Это ширина набора текста независимо от горизонтальной прокрутки.

## Синтаксис

```actionscript
field.textWidth:Number
```

## Результат и ошибки

Свойство доступно для чтения. Значение зависит от метрик шрифта, текста, формата и переносов. Рамка и общий отступ в четыре пикселя относятся к внешнему размеру поля.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
trace(!!field.textWidth);
```

[TextField](TextField.md) · [TextField._width](TextField._width.md) · [TextField.textHeight](TextField.textHeight.md) · [TextField.maxhscroll](TextField.maxhscroll.md) · [Руководство по реализации](../../../flashVM/doc/STANDARD_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2096) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#textWidth)
