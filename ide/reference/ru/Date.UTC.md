# Date.UTC

[English](../en/Date.UTC.md)

Вычисляет миллисекунды эпохи из календарных компонентов UTC. Результат можно передать единственным аргументом в new Date.

## Синтаксис

```actionscript
UTC(year:Number, month:Number, [date:Number], [hour:Number], [minute:Number], [second:Number], [millisecond:Number]):Number
```

## Параметры

- `year` — Четырёхзначный год, например 2024.
- `month` — Номер месяца от 0 для января до 11 для декабря.
- `date` — День месяца, начиная с 1.
- `hour` — Час суток, обычно 0–23.
- `minute` — Минута часа, обычно 0–59.
- `second` — Секунда минуты, обычно 0–59.
- `millisecond` — Миллисекунда внутри секунды, обычно 0–999.

## Результат и поведение

Год и месяц обязательны. По умолчанию день равен 1, поля времени нулевые. Загруженный FlashVM прибавляет 1900 к году меньше 100 и возвращает undefined, если после преобразования осталось меньше двух компонентов.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
trace(Date.UTC(1970, 0, 2)); // 86400000
```

## См. также

[Date](Date.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_YEAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#UTC%28%29)
