# Array.toString

[English](../en/Array.toString.md)

Создать строковое представление Array с запятыми между элементами.

## Синтаксис

```actionscript
values.toString():String
```

## Результат и ошибки

Возвращает результат стандартного преобразования массива с запятыми. Преобразование элементов следует версии SWF и может вызвать их собственное строковое преобразование. Для выбора разделителя используйте [join](Array.join.md). Индексы и длина сохраняются.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `6,7`.

```actionscript
var pair = [6, 7];
trace(pair.toString());
```

[Array.join](Array.join.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_JOIN.md) · [Реализация](../../../flashVM/src/standard/array_generic.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#toString%28%29)
