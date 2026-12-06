# Array.unshift

[English](../en/Array.unshift.md)

Добавить в начало массива один или несколько элементов в порядке аргументов.

## Синтаксис

```actionscript
values.unshift([first:Object[, ...values]]):Number
```

## Параметры

- `first, ...values` — Значения записываются в порядке аргументов. Значение-массив занимает один индекс.

## Результат и ошибки

Возвращает итоговую длину. Вызов без аргументов возвращает текущую длину. Защищённый или слишком большой получатель может дать ошибку или сохранить защищённые слоты по правилам загруженного SWF.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Порядок элементов `20,22,1,2`, длина `4`.

```actionscript
var values = [1, 2];
var size = values.unshift(20, 22);
trace(values.join());
trace(size);
```

[Array.length](Array.length.md) · [Array.shift](Array.shift.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_UNSHIFT.md) · [Реализация](../../../flashVM/src/standard/array_generic.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#unshift%28%29)
