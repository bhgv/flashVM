# Array.pop

[English](../en/Array.pop.md)

Удалить и вернуть последний элемент обычного массива.

## Синтаксис

```actionscript
values.pop():Object
```

## Результат и ошибки

Возвращает удалённое значение или `undefined` для пустого массива. Сам элемент тоже может быть undefined. Оставшиеся индексы сохраняют позиции. При удалении позиции логическая длина уменьшается на один.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `42`, затем `20`.

```actionscript
var values = [20, 42];
var removed = values.pop();
trace(removed);
trace(values[0]);
```

[Array.length](Array.length.md) · [Array.push](Array.push.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_REMOVE.md) · [Реализация](../../../flashVM/src/standard/array_generic.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#pop%28%29)
