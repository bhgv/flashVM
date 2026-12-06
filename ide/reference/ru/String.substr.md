# String.substr

[English](../en/String.substr.md)

Скопировать указанное число единиц UTF-16, начиная с позиции.

## Синтаксис

```actionscript
text.substr(start:Number[, length:Number]):String
```

## Параметры

- `start` — Первая позиция. Отрицательные значения отсчитываются от конца.
- `length` — Количество извлекаемых единиц. Пропустите для остатка строки. В обычном вызове передавайте неотрицательное число.

## Результат и ошибки

Возвращает доступную часть. Положительное количество ограничивается концом строки. Загруженная AVM1 также применяет историческое знаковое переполнение вычисленной границы, включая отрицательные длины, описанные в руководстве.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `nde`, три единицы начиная с индекса `2`.

```actionscript
var text = "render";
trace(text.substr(2, 3));
```

[String.slice](String.slice.md) · [String.substring](String.substring.md) · [Руководство по реализации](../../../flashVM/doc/STRING_LEGACY_INDICES.md) · [Реализация](../../../flashVM/src/standard/string_indexed.inc) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html#substr%28%29)
