# TextFormat.tabStops

[English](../en/TextFormat.tabStops.md) · [TextFormat](TextFormat.md)

Массив позиций табуляции в пикселях от начала строки. Задайте возрастающие позиции и используйте символы табуляции там, где нужно выровнять колонки.

## Свойство

```actionscript
format.tabStops:Array
```

## Доступность

Классический Flash Player 6–8 в диапазоне AVM1. Во FlashVM применяется библиотека текста, с учётом описанных выше ограничений.

## Пример

Пусть label — созданное текстовое поле с заданным текстом.

```actionscript
var format = new TextFormat();
format.tabStops = [40, 100];
label.setTextFormat(format);
```

[Реализация](../../../flashVM/doc/TEXT_TABS.ru.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#tabStops)
