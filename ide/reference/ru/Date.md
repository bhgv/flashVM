# Date

[English](../en/Date.md)

Хранит время в миллисекундах от 1970-01-01 00:00:00 UTC. Методы объекта представляют его в UTC или в местном календаре хоста.

## Синтаксис

```actionscript
Date([yearOrTimevalue:Number], [month:Number], [date:Number], [hour:Number], [minute:Number], [second:Number], [millisecond:Number])
```

## Параметры

- `yearOrTimevalue` — Один числовой аргумент задаёт миллисекунды эпохи. При наличии месяца это год местного календаря.
- `month` — Номер месяца от 0 для января до 11 для декабря.
- `date` — День месяца, начиная с 1.
- `hour` — Час суток, обычно 0–23.
- `minute` — Минута часа, обычно 0–59.
- `second` — Секунда минуты, обычно 0–59.
- `millisecond` — Миллисекунда внутри секунды, обычно 0–999.

## Результат и поведение

Без аргументов берётся текущее время. При вызове с компонентами день по умолчанию равен 1, остальные поля времени нулевые. В загруженном SWF FlashVM прибавляет 1900 к году-компоненту меньше 100.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2));
trace(stamp.getUTCDate()); // 2
```

## См. также

[Date.getTimezoneOffset](Date.getTimezoneOffset.md) · [Date.setTime](Date.setTime.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CONVERSION.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html)
