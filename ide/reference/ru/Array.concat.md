# Array.concat

[English](../en/Array.concat.md)

Создать Array из элементов получателя с добавлением значений или элементов других массивов.

## Синтаксис

```actionscript
values.concat([first:Object[, ...values]]):Array
```

## Параметры

- `first, ...values` — Каждый переданный Array добавляет элементы одного уровня. Остальные значения дают по одному элементу. Без аргументов создаётся копия получателя.

## Результат и ошибки

Возвращает новый Array. Исходные массивы сохраняют порядок и длину. Объекты в результате те же, что и во входных массивах. VM ограничивает работу обхода и может сообщить об ошибке выделения памяти или лимите исполнения.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `x y z`, затем `1`.

```actionscript
var first = ["x"];
var second = ["y", "z"];
var copy = first.concat(second);
trace(copy.join(" "));
trace(first.length);
```

[Array.slice](Array.slice.md) · [Array.push](Array.push.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_CONCAT.md) · [Реализация](../../../flashVM/src/standard/array_generic.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#concat%28%29)
