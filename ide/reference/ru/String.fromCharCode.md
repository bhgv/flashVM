# String.fromCharCode

[English](../en/String.fromCharCode.md)

Создать строку из последовательности кодовых единиц UTF-16.

## Синтаксис

```actionscript
String.fromCharCode([...codes]):String
```

## Параметры

- `...codes` — Каждое число преобразуется в 16-битную кодовую единицу с циклическим переносом. Для символа за пределами основной плоскости передайте старший и младший суррогаты по порядку.

## Результат и ошибки

Возвращает String из переданных единиц. Загруженные SWF преобразуют числовые аргументы по своим правилам AVM1. Ошибки преобразования или выделения памяти передаются вызывающему.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `ABC`.

```actionscript
var text = String.fromCharCode(65, 66, 67);
trace(text);
```

[String.charCodeAt](String.charCodeAt.md) · [String.scalarCount](String.scalarCount.md) · [Руководство по реализации](../../../flashVM/doc/STRING_LEGACY_INDICES.md) · [Реализация](../../../flashVM/src/standard/string.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html#fromCharCode%28%29)
