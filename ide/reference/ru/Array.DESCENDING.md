# Array.DESCENDING

[English](../en/Array.DESCENDING.md)

Запросить у сортировки Array порядок по убыванию.

## Синтаксис

```actionscript
Array.DESCENDING:Number = 2
```

## Результат и ошибки

При необходимости сочетайте с другими независимыми битами. Для `sort` загруженный профиль FlashVM разворачивает итоговый порядок.

## Доступность

Классический Flash Player с версии 7 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `20,10,4`.

```actionscript
var values = [10, 4, 20];
values.sort(Array.NUMERIC + Array.DESCENDING);
trace(values.join());
```

[Array.sort](Array.sort.md) · [Array.sortOn](Array.sortOn.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_SORT_ORDER.md) · [Реализация](../../../flashVM/src/standard/base.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#DESCENDING)
