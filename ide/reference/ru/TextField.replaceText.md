# TextField.replaceText

[English](../en/TextField.replaceText.md)

Заменяет заданный полуоткрытый диапазон обычного текста. Новая строка может вставлять, удалять или заменять символы.

## Синтаксис

```actionscript
field.replaceText(beginIndex:Number, endIndex:Number, newText:String):Void
```

## Параметры

- `beginIndex` — Граница перед первой единицей UTF-16 в диапазоне, с нуля. Используйте границу между целыми скалярами Unicode.
- `endIndex` — Исключающая правая граница диапазона в единицах UTF-16, не больше `length`. Разрезание суррогатной пары не поддерживается.
- `newText` — Строка Unicode для вставки. Пустая строка удаляет диапазон, одинаковые индексы вставляют в указанную позицию.

## Результат и ошибки

Без возвращаемого значения. При необходимости пересчитывает геометрию. Недопустимый диапазон, разрезание суррогатной пары или превышение лимита текста вызывают ошибку. Программное изменение может обновить наблюдателей прокрутки без пользовательского `onChanged`.

## Доступность

Классический Flash Player 7+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Замените первые три единицы, сохранив остаток подписи. В Output появится `Blue pen`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Red pen";
field.replaceText(0, 3, "Blue");
trace(field.text);
```

[TextField](TextField.md) · [TextField.length](TextField.length.md) · [TextField.replaceSel](TextField.replaceSel.md) · [TextField.text](TextField.text.md) · [TextField.onScroller](TextField.onScroller.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_EDIT_EVENTS.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L1556) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#replaceText%28%29)
