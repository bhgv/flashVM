# String

[English](../en/String.md)

![Единицы UTF-16 и индексы символов](../images/string-units-ru.svg)

Представляет или преобразует текст в ActionScript. Для обычного текста используйте строковый литерал и вызывайте методы значения для поиска, извлечения и преобразования.

## Синтаксис

```actionscript
String(value:Object):String
new String([value:Object])
```

## Параметры

- `value` — Значение для преобразования в текст. Объект `new String` хранит преобразованную строку внутри себя.

## Результат и ошибки

Смещения методов String во FlashVM отсчитываются с нуля в единицах UTF-16. Символ за пределами основной плоскости, например `U+1F642`, занимает две единицы. Для позиций в символах Unicode используйте [scalarCount](String.scalarCount.md) и [scalarOffset](String.scalarOffset.md). Извлечение диапазона возвращает новое строковое значение.

При чтении четырёхбайтовой последовательности UTF-8 в литерале загруженного SWF 7 или 8 исторический декодер выдаёт `U+FFFD`. Символ за пределами основной плоскости можно собрать из двух единиц с помощью [String.fromCharCode](String.fromCharCode.md). [Правила чтения литералов](../../../flashVM/doc/SWF_REFERENCE_RUNNER.md#flash-78-literal-and-display-property-probes)

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `7`, затем `Flash`.

```actionscript
var label = "FlashVM";
trace(label.length);
trace(label.slice(0, 5));
```

[String.length](String.length.md) · [String.indexOf](String.indexOf.md) · [String.split](String.split.md) · [String.concat](String.concat.md) · [Руководство по реализации](../../../flashVM/doc/STANDARD_STRING.md) · [Реализация](../../../flashVM/src/standard/string.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html)
