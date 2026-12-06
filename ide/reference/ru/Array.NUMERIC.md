# Array.NUMERIC

[English](../en/Array.NUMERIC.md)

Выбрать числовое сравнение для числовых ключей.

## Синтаксис

```actionscript
Array.NUMERIC:Number = 16
```

## Результат и ошибки

Используйте с данными Number или полями Number. FlashVM в этом режиме напрямую сравнивает два Number. Для значений других типов действуют правила сравнения AVM1.

## Доступность

Классический Flash Player с версии 7 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `4,12,30`.

```actionscript
var values = [12, 4, 30];
values.sort(Array.NUMERIC);
trace(values.join());
```

[Array.sort](Array.sort.md) · [Array.sortOn](Array.sortOn.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_SORT_COERCION.md) · [Реализация](../../../flashVM/src/standard/base.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#NUMERIC)
