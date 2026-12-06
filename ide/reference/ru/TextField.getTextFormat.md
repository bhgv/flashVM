# TextField.getTextFormat

[English](../en/TextField.getTextFormat.md)

Читает текущий формат всего поля, позиции UTF-16 или диапазона.

## Синтаксис

```actionscript
field.getTextFormat():TextFormat
field.getTextFormat(beginIndex:Number):TextFormat
field.getTextFormat(beginIndex:Number, endIndex:Number):TextFormat
```

## Параметры

- `beginIndex` — Граница перед первой единицей UTF-16 в диапазоне, с нуля. Используйте границу между целыми скалярами Unicode.
- `endIndex` — Исключающая правая граница диапазона в единицах UTF-16, не больше `length`. Разрезание суррогатной пары не поддерживается.

## Результат и ошибки

Возвращает новый TextFormat. Один индекс выбирает одну единицу UTF-16. При разных цветах, подчёркивании или размере внутри диапазона соответствующий параметр может быть null. Пустой явный диапазон, обратный порядок, дробные границы и выход за пределы вызывают ошибку. Для дополнительного символа включите всю суррогатную пару.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Прочитайте цвет A после записи подписи с двумя диапазонами. В Output появится `3434393`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.html = true;
field.htmlText = "<font color='#346799'>A</font>B";
var first = field.getTextFormat(0, 1);
trace(first.color);
```

[TextField](TextField.md) · [TextFormat](TextFormat.md) · [TextField.setTextFormat](TextField.setTextFormat.md) · [TextField.getNewTextFormat](TextField.getNewTextFormat.md) · [TextField.length](TextField.length.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L1741) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#getTextFormat%28%29)
