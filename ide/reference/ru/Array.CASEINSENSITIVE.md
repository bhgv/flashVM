# Array.CASEINSENSITIVE

[English](../en/Array.CASEINSENSITIVE.md)

Сравнивать строки с учётом правил регистра AVM1.

## Синтаксис

```actionscript
Array.CASEINSENSITIVE:Number = 1
```

## Результат и ошибки

В загруженных SWF сравнение использует таблицу Flash для отдельных 16-битных единиц. Для числового порядка используйте [NUMERIC](Array.NUMERIC.md).

## Доступность

Классический Flash Player с версии 7 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `apple,Zoo`.

```actionscript
var words = ["Zoo", "apple"];
words.sort(Array.CASEINSENSITIVE);
trace(words.join());
```

[Array.sort](Array.sort.md) · [Array.sortOn](Array.sortOn.md) · [Руководство по реализации](../../../flashVM/doc/STRING_LEGACY_CASE.md) · [Реализация](../../../flashVM/src/standard/base.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#CASEINSENSITIVE)
