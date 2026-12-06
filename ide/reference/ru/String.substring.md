# String.substring

[English](../en/String.substring.md)

Скопировать текст между двумя абсолютными позициями UTF-16.

## Синтаксис

```actionscript
text.substring(start:Number[, end:Number]):String
```

## Параметры

- `start` — Первая граница. Отрицательное значение ограничивается нулём.
- `end` — Вторая граница, ограниченная длиной строки. При пропуске используется конец строки.

## Результат и ошибки

Возвращает единицы от меньшей вычисленной границы до большей, не включая правую. Переставленные границы меняются местами. Используйте [slice](String.slice.md) для отрицательных позиций от конца или пустого результата при обратном диапазоне.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `ren` после перестановки границ.

```actionscript
var text = "render";
trace(text.substring(3, 0));
```

[String.slice](String.slice.md) · [String.substr](String.substr.md) · [Руководство по реализации](../../../flashVM/doc/STRING_LEGACY_INDICES.md) · [Реализация](../../../flashVM/src/standard/string_indexed.inc) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html#substring%28%29)
