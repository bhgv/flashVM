# Array.slice

[English](../en/Array.slice.md)

Скопировать полуоткрытый диапазон позиций в новый Array.

## Синтаксис

```actionscript
values.slice([startIndex:Number = 0[, endIndex:Number]]):Array
```

## Параметры

- `startIndex` — Первая включаемая позиция с нулевого индекса. Отрицательный индекс отсчитывается от длины. По умолчанию ноль.
- `endIndex` — Первая исключаемая позиция. По умолчанию длина массива. Отрицательное значение отсчитывается от конца.

## Результат и ошибки

Возвращает поверхностную копию. Правая граница на уровне начала или раньше даёт пустой Array для обычных диапазонов. Элементы исходного массива сохраняются, объекты остаются общими. Загруженная AVM1 преобразует индексы со знаком. Исторические крайние случаи описаны в руководстве.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `20,30`, затем `4`.

```actionscript
var values = [10, 20, 30, 40];
var middle = values.slice(1, 3);
trace(middle.join());
trace(values.length);
```

[Array.splice](Array.splice.md) · [Array.concat](Array.concat.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_SLICE.md) · [Реализация](../../../flashVM/src/standard/array_generic.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#slice%28%29)
