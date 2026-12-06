# Array.RETURNINDEXEDARRAY

[English](../en/Array.RETURNINDEXEDARRAY.md)

Вернуть исходные индексы элементов в отсортированном порядке.

## Синтаксис

```actionscript
Array.RETURNINDEXEDARRAY:Number = 8
```

## Результат и ошибки

Результат — новый Array индексов с нуля. Каждый индекс указывает на позицию в исходном Array, порядок которого сохраняется.

## Доступность

Классический Flash Player с версии 7 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит индексы `1,2,0`, затем исходные значения.

```actionscript
var values = [30, 10, 20];
var order = values.sort(Array.NUMERIC + Array.RETURNINDEXEDARRAY);
trace(order.join());
trace(values.join());
```

[Array.sort](Array.sort.md) · [Array.sortOn](Array.sortOn.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_SORT_COPYBACK.md) · [Реализация](../../../flashVM/src/standard/base.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#RETURNINDEXEDARRAY)
