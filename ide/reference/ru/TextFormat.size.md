# TextFormat.size

[English](../en/TextFormat.size.md) · [TextFormat](TextFormat.md)

Размер шрифта в пикселях от 1 до 4096 во FlashVM. Видимая высота и высота над базовой линией зависят от метрик шрифта.

## Свойство

```actionscript
format.size:Number
```

## Доступность

Классический Flash Player 6–8 в диапазоне AVM1. Во FlashVM применяется библиотека текста, с учётом описанных выше ограничений.

## Пример

Пусть label — созданное текстовое поле с заданным текстом.

```actionscript
var format = new TextFormat();
format.size = 18;
label.setTextFormat(format);
```

[Реализация](../../../flashVM/doc/STANDARD_TEXT.ru.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#size)
