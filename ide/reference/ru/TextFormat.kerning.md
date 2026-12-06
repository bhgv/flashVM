# TextFormat.kerning

[English](../en/TextFormat.kerning.md) · [TextFormat](TextFormat.md)

Включить корректировку интервалов между парами глифов, если её задаёт шрифт. В новом TextFormat FlashVM кернинг выключен. Видимый результат зависит от шейпинга и выбранного шрифта.

## Свойство

```actionscript
format.kerning:Boolean
```

## Доступность

Классический Flash Player 8–8 в диапазоне AVM1. Во FlashVM применяется библиотека текста, с учётом описанных выше ограничений.

## Пример

Пусть label — созданное текстовое поле с заданным текстом.

```actionscript
var format = new TextFormat();
format.kerning = true;
label.setTextFormat(format);
```

[Реализация](../../../flashVM/doc/TEXT_KERNING.ru.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#kerning)
