# TextFormat.underline

[English](../en/TextFormat.underline.md) · [TextFormat](TextFormat.md)

Нарисовать подчёркивание по положению и толщине из метрик шрифта. Подчёркивание оформляет строку, сохраняя ширину текста.

## Свойство

```actionscript
format.underline:Boolean
```

## Доступность

Классический Flash Player 6–8 в диапазоне AVM1. Во FlashVM применяется библиотека текста, с учётом описанных выше ограничений.

## Пример

Пусть label — созданное текстовое поле с заданным текстом.

```actionscript
var format = new TextFormat();
format.underline = true;
label.setTextFormat(format);
```

[Реализация](../../../flashVM/doc/TEXT_UNDERLINE.ru.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#underline)
