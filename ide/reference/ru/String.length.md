# String.length

[English](../en/String.length.md)

Прочитать длину строки в единицах UTF-16.

## Синтаксис

```actionscript
text.length:Number
```

## Результат и ошибки

Для примитивной строки длина относится к сохранённому тексту. Один символ за пределами основной плоскости даёт две единицы. У объекта String в загруженном FlashVM есть собственное поле длины. Запись в незащищённое поле меняет его, а хранимый текст и символьные методы продолжают использовать исходные единицы.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `4`, поскольку средний символ занимает суррогатную пару.

```actionscript
var smile = String.fromCharCode(55357, 56898);
var text = "A" + smile + "B";
trace(text.length);
```

[String.scalarCount](String.scalarCount.md) · [String.charAt](String.charAt.md) · [Руководство по реализации](../../../flashVM/doc/STRING_LEGACY_LENGTH.md) · [Реализация](../../../flashVM/src/standard/string_indexed.inc) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html#length)
