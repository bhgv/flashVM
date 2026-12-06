# String.slice

[English](../en/String.slice.md)

Скопировать полуоткрытый диапазон единиц UTF-16, сохраняя исходную строку.

## Синтаксис

```actionscript
text.slice(start:Number[, end:Number]):String
```

## Параметры

- `start` — Первая включаемая позиция. Отрицательное значение отсчитывается от конца.
- `end` — Первая исключаемая позиция. Отрицательные значения отсчитываются от конца. При пропуске используется длина строки.

## Результат и ошибки

Возвращает текст ограниченного диапазона. Конец на уровне начала или раньше даёт пустую строку. Чтобы в результате сохранился полный символ за пределами основной плоскости, выбирайте границы символов.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `der`, начиная за три единицы до конца.

```actionscript
var text = "render";
trace(text.slice(0 - 3));
```

[String.substring](String.substring.md) · [String.substr](String.substr.md) · [String.scalarOffset](String.scalarOffset.md) · [Руководство по реализации](../../../flashVM/doc/STRING_LEGACY_INDICES.md) · [Реализация](../../../flashVM/src/standard/string_indexed.inc) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html#slice%28%29)
