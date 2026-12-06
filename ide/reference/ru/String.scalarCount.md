# String.scalarCount

[English](../en/String.scalarCount.md)

Подсчитать позиции символов Unicode внутри диапазона UTF-16.

## Синтаксис

```actionscript
text.scalarCount([first:Number = 0[, last:Number]]):Number
```

## Параметры

- `first` — Первая позиция UTF-16, ограниченная длиной строки. По умолчанию ноль.
- `last` — Правая граница UTF-16, не входящая в диапазон. Ограничивается длиной строки, по умолчанию равна ей.

## Результат и ошибки

Возвращает число символов в диапазоне. Полная суррогатная пара считается за один символ. Суррогат без пары в выбранном диапазоне считается за одну единицу. Обратный диапазон возвращает ноль. Считаются позиции отдельных символов Unicode, а составные графемы могут состоять из нескольких таких позиций.

## Доступность

Расширение String для AVM1 FlashVM. Доступно в локальном и парном контексте с библиотекой String.

## Пример

Выводит `3` позиции символов и `4` единицы UTF-16.

```actionscript
var smile = String.fromCharCode(55357, 56898);
var text = "A" + smile + "B";
trace(text.scalarCount());
trace(text.length);
```

[String.scalarOffset](String.scalarOffset.md) · [String.length](String.length.md) · [Руководство по реализации](../../../flashVM/doc/STRING_SCALAR_COUNT.ru.md) · [Реализация](../../../flashVM/src/standard/string_indexed.inc)
