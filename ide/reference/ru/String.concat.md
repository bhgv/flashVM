# String.concat

[English](../en/String.concat.md)

Добавить строковое представление каждого аргумента к значению получателя.

## Синтаксис

```actionscript
text.concat([first:Object[, ...values]]):String
```

## Параметры

- `first, ...values` — Необязательные значения преобразуются в порядке аргументов по строковым правилам активного SWF.

## Результат и ошибки

Возвращает объединённую строку. Строки неизменяемы, исходное значение сохраняется. Ошибки преобразования и ресурсов передаются вызывающему. Для объединения Array с разделителями используйте [Array.join](Array.join.md).

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `size=42`, затем `size`.

```actionscript
var prefix = "size";
trace(prefix.concat("=", 42));
trace(prefix);
```

[String](String.md) · [Array.join](Array.join.md) · [Руководство по реализации](../../../flashVM/doc/STANDARD_STRING.md) · [Реализация](../../../flashVM/src/standard/string.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html#concat%28%29)
