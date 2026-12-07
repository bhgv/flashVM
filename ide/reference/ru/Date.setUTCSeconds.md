# Date.setUTCSeconds

[English](../en/Date.setUTCSeconds.md)

Меняет секунду минуты в UTC.

## Синтаксис

```actionscript
setUTCSeconds(second:Number, [millisecond:Number]):Number
```

## Параметры

- `second` — Секунда минуты, обычно 0–59.
- `millisecond` — Миллисекунда внутри секунды, обычно 0–999. При пропуске сохраняется прежний компонент.

## Результат и поведение

Изменяет этот Date и возвращает новые миллисекунды эпохи или NaN. Переполнение календарного компонента может изменить соседние поля.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setUTCSeconds(45);
trace(stamp.getUTCSeconds()); // 45
```

## См. также

[Date](Date.md) · [Date.getUTCSeconds](Date.getUTCSeconds.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setUTCSeconds%28%29)
