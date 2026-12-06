# TextFormat.getTextExtent

[English](../en/TextFormat.getTextExtent.md)

Измерить строку с помощью [TextFormat](TextFormat.md) до создания поля.

## Синтаксис

```actionscript
format.getTextExtent(text:String, [width:Number]):Object
```

## Параметры

- `text` — Строка для шейпинга с этим форматом и зарегистрированным либо встроенным шрифтом контекста.
- `width` — Необязательная положительная ширина переноса в пикселях. Без неё используются естественные ширины строк.

## Результат и ошибки

Возвращает `ascent`, `descent`, `width`, `height`, `textFieldWidth` и `textFieldHeight` в пикселях. Размеры поля включают суммарную кромку 4 пикселя. Во FlashVM ширина поля также учитывает левый и правый отступы и отступ блока. Неподдерживаемый формат, отсутствующий шрифт или неположительная ширина дают ошибку.

## Доступность

Flash Player 6–8 в диапазоне справочника AVM1. FlashVM нужны текстовая библиотека и загруженный шрифт. DisVM необязательна.

## Пример

С зарегистрированным шрифтом по умолчанию сравните естественную высоту и высоту после переноса.

```actionscript
var format = new TextFormat();
format.size = 18;
var sample = "See the full API reference";
trace(format.getTextExtent(sample).height);
trace(format.getTextExtent(sample, 80).height);
```

[Руководство](../../../flashVM/doc/STANDARD_TEXT.ru.md)
