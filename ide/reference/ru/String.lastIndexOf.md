# String.lastIndexOf

[English](../en/String.lastIndexOf.md)

Найти последнее вхождение подстроки в выбранном диапазоне поиска.

## Синтаксис

```actionscript
text.lastIndexOf(value:String[, startIndex:Number]):Number
```

## Параметры

- `value` — Искомая подстрока сравнивается по точным единицам UTF-16.
- `startIndex` — Необязательная начальная позиция в единицах UTF-16. При пропуске поиск идёт от конца строки. Начальная позиция задаёт наибольший допустимый индекс. В загруженном FlashVM отрицательная позиция даёт отказ.

## Результат и ошибки

Возвращает индекс совпадения с нуля или `-1`, если совпадений нет. В загруженном FlashVM вызов без искомого значения даёт `undefined`. Регистр учитывается.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `8` для второго вхождения.

```actionscript
var text = "one two one";
trace(text.lastIndexOf("one", 11));
```

[String.indexOf](String.indexOf.md) · [String.length](String.length.md) · [Руководство по реализации](../../../flashVM/doc/STRING_LEGACY_SEARCH.md) · [Реализация](../../../flashVM/src/standard/string_indexed.inc) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html#lastIndexOf%28%29)
