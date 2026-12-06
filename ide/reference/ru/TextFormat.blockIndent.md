# TextFormat.blockIndent

[English](../en/TextFormat.blockIndent.md) · [TextFormat](TextFormat.md)

Горизонтальный отступ всего абзаца в пикселях. FlashVM прибавляет его к leftMargin каждой строки. indent задаёт отдельный сдвиг первой строки.

## Свойство

```actionscript
format.blockIndent:Number
```

## Доступность

Классический Flash Player 6–8 в диапазоне AVM1. Во FlashVM применяется библиотека текста, с учётом описанных выше ограничений.

## Пример

Пусть label — созданное текстовое поле с заданным текстом.

```actionscript
var format = new TextFormat();
format.blockIndent = 16;
label.setTextFormat(format);
```

[Реализация](../../../flashVM/doc/TEXT_INSETS.ru.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#blockIndent)
