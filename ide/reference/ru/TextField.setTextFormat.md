# TextField.setTextFormat

[English](../en/TextField.setTextFormat.md)

Применить настройки format к уже записанному тексту. Значения null сохраняют соответствующие прежние настройки.

## Синтаксис

```actionscript
field.setTextFormat(format:TextFormat):Void
```

## Контракт

Передайте [TextFormat](TextFormat.md) из этого контекста. Классический Flash также принимает один или два индекса UTF-16 перед форматом. Однородный форматтер FlashVM применяет формат ко всему полю. При отсутствии шрифта или неподдерживаемой настройке раскладка сохраняется.

## Доступность

Flash Player 6–8 · текстовая библиотека FlashVM

## Пример

```actionscript
var format = new TextFormat();
format.size = 18;
field.setTextFormat(format);
```

[Руководство](../../../flashVM/doc/STANDARD_TEXT.ru.md)
