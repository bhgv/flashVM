# Array.join

[English](../en/Array.join.md)

Собрать строку из элементов массива, помещая разделитель между позициями.

## Синтаксис

```actionscript
values.join([delimiter:String = ","]):String
```

## Параметры

- `delimiter` — Необязательная строка-разделитель. По умолчанию запятая, а пустая строка склеивает части вплотную. Явное `undefined` преобразуется по правилам версии загруженного SWF.

## Результат и ошибки

Возвращает String, сохраняя индексы массива. FlashVM преобразует части по версии загруженного SWF. Например, часть со значением undefined до SWF 7 пуста, а с SWF 7 становится `undefined`. Преобразование элемента может выполнить сценарий или закончиться ошибкой.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `left / right`.

```actionscript
var parts = ["left", "right"];
trace(parts.join(" / "));
```

[Array.toString](Array.toString.md) · [Array.concat](Array.concat.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_JOIN.md) · [Реализация](../../../flashVM/src/standard/array_generic.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#join%28%29)
