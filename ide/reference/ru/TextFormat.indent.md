# TextFormat.indent

[English](../en/TextFormat.indent.md) · [TextFormat](TextFormat.md)

Горизонтальный сдвиг первой строки в пикселях. Положительное значение сдвигает её внутрь. Итоговое начало строки должно укладываться в допустимую геометрию поля.

## Свойство

```actionscript
format.indent:Number
```

## Доступность

Классический Flash Player 6–8 в диапазоне AVM1. Во FlashVM применяется библиотека текста, с учётом описанных выше ограничений.

## Пример

Пусть label — созданное текстовое поле с заданным текстом.

```actionscript
var format = new TextFormat();
format.indent = 8;
label.setTextFormat(format);
```

[Реализация](../../../flashVM/doc/TEXT_INDENT.ru.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#indent)
