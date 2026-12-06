# String.scalarOffset

[English](../en/String.scalarOffset.md)

Преобразовать позицию символа в смещение UTF-16 этой строки.

## Синтаксис

```actionscript
text.scalarOffset([count:Number = 0]):Number
```

## Параметры

- `count` — Число позиций символов от начала. Пропуск или отрицательное число выбирает начало.

## Результат и ошибки

Возвращает соответствующую позицию с нуля в единицах UTF-16. Суррогатная пара продвигает позицию на две единицы. Число за концом даёт длину строки. Передайте смещение в [slice](String.slice.md) или API с позициями UTF-16.

## Доступность

Расширение String для AVM1 FlashVM. Доступно в локальном и парном контексте с библиотекой String.

## Пример

Выводит `3`, затем `B`.

```actionscript
var smile = String.fromCharCode(55357, 56898);
var text = "A" + smile + "B";
var afterEmoji = text.scalarOffset(2);
trace(afterEmoji);
trace(text.slice(afterEmoji));
```

[String.scalarCount](String.scalarCount.md) · [String.slice](String.slice.md) · [Руководство по реализации](../../../flashVM/doc/STRING_SCALAR_OFFSET.ru.md) · [Реализация](../../../flashVM/src/standard/string_indexed.inc)
