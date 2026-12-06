# TextFormat.rightMargin

[English](../en/TextFormat.rightMargin.md) · [TextFormat](TextFormat.md)

Правый отступ абзаца в пикселях. При включённом переносе уменьшает доступную ширину строки.

## Свойство

```actionscript
format.rightMargin:Number
```

## Доступность

Классический Flash Player 6–8 в диапазоне AVM1. Во FlashVM применяется библиотека текста, с учётом описанных выше ограничений.

## Пример

Пусть label — созданное текстовое поле с заданным текстом.

```actionscript
var format = new TextFormat();
format.rightMargin = 12;
label.setTextFormat(format);
```

[Реализация](../../../flashVM/doc/TEXT_INSETS.ru.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#rightMargin)
