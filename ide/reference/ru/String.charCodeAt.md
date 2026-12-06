# String.charCodeAt

[English](../en/String.charCodeAt.md)

Прочитать числовой код одной единицы UTF-16.

## Синтаксис

```actionscript
text.charCodeAt([index:Number = 0]):Number
```

## Параметры

- `index` — Позиция UTF-16 с нуля, по умолчанию ноль во FlashVM.

## Результат и ошибки

Допустимая позиция даёт целое от 0 до 65 535. За пределами диапазона возвращается `NaN`, кроме загруженного SWF 5, где неотрицательная позиция от конца и дальше даёт ноль. [FromCharCode](String.fromCharCode.md) создаёт строку из кодовых единиц.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `90`, кодовую единицу `Z`.

```actionscript
var text = "AZ";
trace(text.charCodeAt(1));
```

[String.charAt](String.charAt.md) · [String.fromCharCode](String.fromCharCode.md) · [Руководство по реализации](../../../flashVM/doc/STRING_LEGACY_INDICES.md) · [Реализация](../../../flashVM/src/standard/string_indexed.inc) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html#charCodeAt%28%29)
