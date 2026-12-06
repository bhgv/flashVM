# Array.length

[English](../en/Array.length.md)

Прочитать или задать логическую длину Array.

## Синтаксис

```actionscript
values.length:Number
```

## Результат и ошибки

У обычного массива запись за текущим концом увеличивает длину до нового индекса плюс один. Уменьшение длины удаляет обычные элементы за новой границей. Пропуски входят в логическую длину. Для переопределённых и защищённых свойств длины и индексов загруженных SWF действуют правила из руководства по реализации.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `2`, затем `undefined` для удалённого элемента.

```actionscript
var values = [10, 20, 42];
values.length = 2;
trace(values.length);
trace(values[2]);
```

[Array](Array.md) · [Array.push](Array.push.md) · [Array.splice](Array.splice.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_INDEX_LIVE_LENGTH.md) · [Реализация](../../../flashVM/src/standard/array_generic.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#length)
