# String.charAt

[English](../en/String.charAt.md)

Скопировать одну единицу UTF-16 по выбранной нулевой позиции.

## Синтаксис

```actionscript
text.charAt([index:Number = 0]):String
```

## Параметры

- `index` — Позиция в единицах UTF-16. При пропуске FlashVM выбирает первую единицу.

## Результат и ошибки

Возвращает строку из одной единицы либо пустую строку за пределами диапазона. Если выбрана половина суррогатной пары, результат содержит эту единицу. Для границ целого символа используйте [scalarOffset](String.scalarOffset.md).

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `a`.

```actionscript
var text = "cat";
trace(text.charAt(1));
```

[String.charCodeAt](String.charCodeAt.md) · [String.slice](String.slice.md) · [Руководство по реализации](../../../flashVM/doc/STRING_LEGACY_INDICES.md) · [Реализация](../../../flashVM/src/standard/string_indexed.inc) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html#charAt%28%29)
