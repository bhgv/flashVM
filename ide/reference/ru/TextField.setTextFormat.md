# TextField.setTextFormat

[English](../en/TextField.setTextFormat.md)

Применяет формат к существующему тексту. Можно изменить основной стиль поля или оформить часть текста поддержанным атрибутом.

## Синтаксис

```actionscript
field.setTextFormat(format:TextFormat):Void
field.setTextFormat(beginIndex:Number, format:TextFormat):Void
field.setTextFormat(beginIndex:Number, endIndex:Number, format:TextFormat):Void
```

## Параметры

- `beginIndex` — Граница перед первой единицей UTF-16 в диапазоне, с нуля. Используйте границу между целыми скалярами Unicode.
- `endIndex` — Исключающая правая граница диапазона в единицах UTF-16, не больше `length`. Разрезание суррогатной пары не поддерживается.
- `format` — Объект `TextFormat` из того же контекста. Параметры null и undefined сохраняют прежние значения соответствующих атрибутов.

## Результат и ошибки

Без возвращаемого значения. Без индексов или с диапазоном всего поля применяется поддерживаемый формат ко всему тексту. У части текста можно менять цвет и подчёркивание. Другие изменения в части текста не поддерживаются. Пустой диапазон ничего не меняет, некорректные границы вызывают ошибку. Для поддержанных сочетаний размеров и начертаний используйте `htmlText`.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Задайте новый размер для всей подписи и прочитайте формат первой буквы. В Output появится `18`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
var style = field.getTextFormat();
style.size = 18;
field.setTextFormat(style);
var first = field.getTextFormat(0, 1);
trace(first.size);
```

[TextField](TextField.md) · [TextFormat](TextFormat.md) · [TextField.getTextFormat](TextField.getTextFormat.md) · [TextField.setNewTextFormat](TextField.setNewTextFormat.md) · [TextField.htmlText](TextField.htmlText.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L1780) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#setTextFormat%28%29)
