# String.split

[English](../en/String.split.md)

Разбить String на части в местах появления разделителя.

## Синтаксис

```actionscript
text.split([delimiter:String[, limit:Number]]):Array
```

## Параметры

- `delimiter` — Строка-разделитель. Пустая строка в загруженном SWF 6–8 делит по единицам UTF-16. SWF 5 при пропуске использует запятую, а при явной пустой строке возвращает исходную строку целиком.
- `limit` — Необязательный максимум числа частей. Загруженный профиль преобразует его в знаковый Int32 и ограничивает отрицательное значение нулём. Исторический вариант с целой строкой может вернуть одну часть независимо от лимита.

## Результат и ошибки

Возвращает новый Array частей. Совпадение использует точные единицы UTF-16 разделителя. Сохраните нужные части результата. Ошибки преобразования, памяти и лимита исполнения передаются вызывающему.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит первые два поля `north + east`.

```actionscript
var address = "north/east/west";
var parts = address.split("/", 2);
trace(parts.join(" + "));
```

[String.indexOf](String.indexOf.md) · [Array.join](Array.join.md) · [Руководство по реализации](../../../flashVM/doc/STRING_LEGACY_SPLIT.md) · [Реализация](../../../flashVM/src/standard/string.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html#split%28%29)
