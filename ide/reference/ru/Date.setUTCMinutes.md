# Date.setUTCMinutes

[English](../en/Date.setUTCMinutes.md)

Меняет минуту часа в UTC.

## Синтаксис

```actionscript
setUTCMinutes(minute:Number, [second:Number], [millisecond:Number]):Number
```

## Параметры

- `minute` — Минута часа, обычно 0–59.
- `second` — Секунда минуты, обычно 0–59. При пропуске сохраняется прежний компонент.
- `millisecond` — Миллисекунда внутри секунды, обычно 0–999. При пропуске сохраняется прежний компонент.

## Результат и поведение

Изменяет этот Date и возвращает новые миллисекунды эпохи или NaN. Переполнение календарного компонента может изменить соседние поля.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setUTCMinutes(30);
trace(stamp.getUTCMinutes()); // 30
```

## См. также

[Date](Date.md) · [Date.getUTCMinutes](Date.getUTCMinutes.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setUTCMinutes%28%29)
