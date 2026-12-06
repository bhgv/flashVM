# Array.shift

[English](../en/Array.shift.md)

Удалить и вернуть первый элемент обычного массива.

## Синтаксис

```actionscript
values.shift():Object
```

## Результат и ошибки

Возвращает удалённое значение или `undefined` для пустого массива. Сам элемент тоже может быть undefined. Следующие элементы сдвигаются на одну позицию к началу. При удалении позиции логическая длина уменьшается на один.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `20`, затем `42`.

```actionscript
var values = [20, 42];
var removed = values.shift();
trace(removed);
trace(values[0]);
```

[Array.length](Array.length.md) · [Array.unshift](Array.unshift.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_REMOVE.md) · [Реализация](../../../flashVM/src/standard/array_generic.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#shift%28%29)
