# TextFormat.leftMargin

[English](../en/TextFormat.leftMargin.md) · [TextFormat](TextFormat.md)

Левый отступ абзаца в пикселях. При переносе строк учитывается вместе с rightMargin и blockIndent.

## Свойство

```actionscript
format.leftMargin:Number
```

## Доступность

Классический Flash Player 6–8 в диапазоне AVM1. Во FlashVM применяется библиотека текста, с учётом описанных выше ограничений.

## Пример

Пусть label — созданное текстовое поле с заданным текстом.

```actionscript
var format = new TextFormat();
format.leftMargin = 12;
label.setTextFormat(format);
```

[Реализация](../../../flashVM/doc/TEXT_INSETS.ru.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#leftMargin)
