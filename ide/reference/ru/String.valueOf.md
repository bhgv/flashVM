# String.valueOf

[English](../en/String.valueOf.md)

Прочитать примитивное текстовое значение String.

## Синтаксис

```actionscript
text.valueOf():String
```

## Результат и ошибки

Объект String возвращает хранимую строку как примитив, включая встроенный NUL. В загруженном FlashVM вызов метода String для объекта другого типа возвращает `undefined`. Для преобразования произвольного значения используйте глобальный `String(value)`.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `ready`.

```actionscript
var label = "ready";
trace(label.valueOf());
```

[String.toString](String.toString.md) · [String](String.md) · [Руководство по реализации](../../../flashVM/doc/STRING_LEGACY_VALUE.md) · [Реализация](../../../flashVM/src/standard/string.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html#valueOf%28%29)
