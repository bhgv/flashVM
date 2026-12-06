# Array.UNIQUESORT

[English](../en/Array.UNIQUESORT.md)

Отклонить сортировку при равенстве двух элементов по сравнению.

## Синтаксис

```actionscript
Array.UNIQUESORT:Number = 4
```

## Результат и ошибки

Вызов возвращает числовой ноль, если найден одинаковый ключ. FlashVM сохраняет исходный порядок. Побочные эффекты пользовательского компаратора могли уже произойти.

## Доступность

Классический Flash Player с версии 7 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `0` и `9,2,2`.

```actionscript
var values = [9, 2, 2];
trace(values.sort(Array.NUMERIC + Array.UNIQUESORT));
trace(values.join());
```

[Array.sort](Array.sort.md) · [Array.sortOn](Array.sortOn.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_SORT_COERCION.md) · [Реализация](../../../flashVM/src/standard/base.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#UNIQUESORT)
