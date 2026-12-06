# TextFormat.align

[English](../en/TextFormat.align.md) · [TextFormat](TextFormat.md)

Выравнивание абзаца. Используйте "left", "center" либо "right". Значение "justify" появилось во Flash Player 8 и требует профиля FlashVM с выравниванием по ширине.

## Свойство

```actionscript
format.align:String
```

## Доступность

Классический Flash Player 6–8 в диапазоне AVM1. Во FlashVM применяется библиотека текста, с учётом описанных выше ограничений.

## Пример

Пусть label — созданное текстовое поле с заданным текстом.

```actionscript
var format = new TextFormat();
format.align = "center";
label.setTextFormat(format);
```

[Реализация](../../../flashVM/doc/TEXT_JUSTIFY.ru.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#align)
