# TextFormat.letterSpacing

[English](../en/TextFormat.letterSpacing.md) · [TextFormat](TextFormat.md)

Знаковая добавка к расстоянию между глифами в пикселях. FlashVM принимает дробные значения в поддерживаемом режиме «один глиф на символ Unicode». Сложные кластеры могут быть отклонены.

## Свойство

```actionscript
format.letterSpacing:Number
```

## Доступность

Классический Flash Player 8–8 в диапазоне AVM1. Во FlashVM применяется библиотека текста, с учётом описанных выше ограничений.

## Пример

Пусть label — созданное текстовое поле с заданным текстом.

```actionscript
var format = new TextFormat();
format.letterSpacing = 0.5;
label.setTextFormat(format);
```

[Реализация](../../../flashVM/doc/TEXT_SPACING.ru.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#letterSpacing)
