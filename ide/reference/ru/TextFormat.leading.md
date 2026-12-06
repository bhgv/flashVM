# TextFormat.leading

[English](../en/TextFormat.leading.md) · [TextFormat](TextFormat.md)

Добавочный интервал между базовыми линиями в пикселях. Положительное число увеличивает интервал. Отрицательное допустимо при положительном итоговом шаге строк.

## Свойство

```actionscript
format.leading:Number
```

## Доступность

Классический Flash Player 6–8 в диапазоне AVM1. Во FlashVM применяется библиотека текста, с учётом описанных выше ограничений.

## Пример

Пусть label — созданное текстовое поле с заданным текстом.

```actionscript
var format = new TextFormat();
format.leading = 3;
label.setTextFormat(format);
```

[Реализация](../../../flashVM/doc/STANDARD_TEXT.ru.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#leading)
