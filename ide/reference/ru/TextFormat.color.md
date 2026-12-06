# TextFormat.color

[English](../en/TextFormat.color.md) · [TextFormat](TextFormat.md)

Цвет текста в виде целого RGB от 0x000000 до 0xFFFFFF. Старший байт задаёт красный. Прозрачность поля устанавливается отдельно.

## Свойство

```actionscript
format.color:Number
```

## Доступность

Классический Flash Player 6–8 в диапазоне AVM1. Во FlashVM применяется библиотека текста, с учётом описанных выше ограничений.

## Пример

Пусть label — созданное текстовое поле с заданным текстом.

```actionscript
var format = new TextFormat();
format.color = 0x174C69;
label.setTextFormat(format);
```

[Реализация](../../../flashVM/doc/STANDARD_TEXT.ru.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#color)
