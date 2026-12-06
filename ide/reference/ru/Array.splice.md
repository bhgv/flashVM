# Array.splice

[English](../en/Array.splice.md)

Удалить диапазон и при необходимости вставить новые значения в его начале.

## Синтаксис

```actionscript
values.splice(startIndex:Number[, deleteCount:Number[, ...insert]]):Array
```

## Параметры

- `startIndex` — Первая затронутая позиция с нуля. Отрицательное значение обычно отсчитывается от конца.
- `deleteCount` — Число удаляемых позиций. Ноль вставляет без удаления. При пропуске в загруженном SWF удаляется остаток массива.
- `...insert` — Необязательные значения для вставки в порядке аргументов.

## Результат и ошибки

Возвращает Array удалённых значений и меняет получателя. Защита получателя и лимиты ресурсов влияют на применимость изменений. После ошибки ранее записанные изменения могут сохраниться. Для копии без изменения используйте [slice](Array.slice.md).

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `20`, затем `10,42,30`.

```actionscript
var values = [10, 20, 30];
var removed = values.splice(1, 1, 42);
trace(removed.join());
trace(values.join());
```

[Array.slice](Array.slice.md) · [Array.length](Array.length.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_SPLICE_MUTATION.md) · [Реализация](../../../flashVM/src/standard/array_generic.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#splice%28%29)
