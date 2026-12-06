# Array.push

[English](../en/Array.push.md)

Добавить в конец массива один или несколько элементов в порядке аргументов.

## Синтаксис

```actionscript
values.push([first:Object[, ...values]]):Number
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
var values = [20, 22];
var size = values.push(1, 2);
trace(values.join());
trace(size);
```

[Array.length](Array.length.md) · [Array.pop](Array.pop.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_PUSH.md) · [Реализация](../../../flashVM/src/standard/array_generic.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#push%28%29)
