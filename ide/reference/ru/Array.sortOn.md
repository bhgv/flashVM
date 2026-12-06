# Array.sortOn

[English](../en/Array.sortOn.md)

Отсортировать элементы массива по одному или нескольким именованным полям.

## Синтаксис

```actionscript
values.sortOn(fieldName:Object[, options:Object]):Object
```

## Параметры

- `fieldName` — Имя поля строкой или массив имён в порядке приоритета сравнения.
- `options` — Числовая маска или массив масок в порядке имён полей. Отдельные флаги описаны в [Array.sort](Array.sort.md). Для одного поля используйте одну числовую маску.

## Результат и ошибки

Обычно меняет порядок и возвращает получателя. Следующие поля сравниваются при равенстве предыдущих. Индексная и уникальная сортировка могут вернуть массив индексов или ноль. В загруженном FlashVM sortOn читает сохранённые поля при сравнении. Выбор полей и сортировка учитываются в лимите исполнения.

## Доступность

Классический Flash Player с версии 6 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Первым окажется наименьшее числовое значение, поэтому вывод будет `4`.

```actionscript
var left = [];
left.score = 12;
var right = [];
right.score = 4;
var rows = [left, right];
rows.sortOn("score", Array.NUMERIC);
var first = rows[0];
trace(first.score);
```

[Array.sort](Array.sort.md) · [Array.NUMERIC](Array.NUMERIC.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_SORT_ON_ARGUMENTS.md) · [Реализация](../../../flashVM/src/standard/base.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#sortOn%28%29)
