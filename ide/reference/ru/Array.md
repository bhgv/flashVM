# Array

[English](../en/Array.md)

Хранит упорядоченный набор значений с нулевой индексацией. Array допускает пропуски и может содержать строки, числа, массивы и другие значения.

## Синтаксис

```actionscript
new Array()
new Array(length:Number)
new Array(first:Object, second:Object[, ...values])
```

## Параметры

- `length` — Один числовой аргумент задаёт начальную логическую длину. Литерал `[42]` создаёт один элемент с числовым значением `42`.
- `first, second, ...values` — Значения сохраняются в последовательных индексах. Одно нечисловое значение тоже принимается как элемент.

## Результат и ошибки

Конструктор создаёт новый Array. [Length](Array.length.md) даёт логический размер, [concat](Array.concat.md) и [slice](Array.slice.md) создают поверхностную копию, [splice](Array.splice.md) меняет элементы, [sort](Array.sort.md) меняет порядок. Вложенные объекты могут быть общими у нескольких массивов.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Массив хранит три строки в порядке добавления. В выводе они соединены стрелками.

```actionscript
var queue = ["build", "test"];
queue.push("run");
trace(queue.join(" → "));
```

[Array.push](Array.push.md) · [Array.join](Array.join.md) · [Array.length](Array.length.md) · [Array.sortOn](Array.sortOn.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_PROTOTYPE.md) · [Реализация](../../../flashVM/src/standard/base.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html)
