# Array.sort

[English](../en/Array.sort.md)

Отсортировать Array по обычному порядку или функции сравнения вызывающего.

## Синтаксис

```actionscript
values.sort([options:Number]):Object
values.sort(compareFunction:Function[, options:Number]):Object
```

## Параметры

- `compareFunction` — Необязательная функция получает два значения. Верните отрицательное число для размещения первого до второго, ноль при равном порядке или положительное для размещения после второго.
- `options` — Числовая маска. Ноль по умолчанию сравнивает строковые представления по возрастанию. Можно сочетать отдельные флаги [CASEINSENSITIVE](Array.CASEINSENSITIVE.md), [DESCENDING](Array.DESCENDING.md), [UNIQUESORT](Array.UNIQUESORT.md), [RETURNINDEXEDARRAY](Array.RETURNINDEXEDARRAY.md) и [NUMERIC](Array.NUMERIC.md).

## Результат и ошибки

Обычно изменяет порядок и возвращает получателя. В индексном режиме возвращает исходные индексы в порядке сортировки и сохраняет порядок получателя. При повторе ключа уникальная сортировка возвращает ноль. Загруженный профиль может вызвать компаратор несколько раз и ограничивает общую работу. Компаратору лучше обходиться без побочных эффектов.

## Доступность

Классическая сортировка с Flash Player 5. Именованные флаги с Player 7. Доступно в библиотеке AVM1 FlashVM.

## Пример

Выводит `4,12,40` при числовом сравнении.

```actionscript
var sizes = [40, 4, 12];
sizes.sort(Array.NUMERIC);
trace(sizes.join());
```

[Array.sortOn](Array.sortOn.md) · [Array.RETURNINDEXEDARRAY](Array.RETURNINDEXEDARRAY.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_SORT_ARGUMENTS.md) · [Реализация](../../../flashVM/src/standard/base.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#sort%28%29)
