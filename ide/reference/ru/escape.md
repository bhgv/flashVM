# escape

[English](../en/escape.md)

Кодирует строку с помощью процентных последовательностей Flash. Используйте для отдельных полей данных старого формата и декодируйте функцией unescape.

## Синтаксис

```actionscript
escape(expression:String) : String
```

## Параметры

- `expression` — Исходная строка для кодирования.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот стандартный API в SWF версий 5–8. Самостоятельный плеер и плеер в связке с DisVM используют одну реализацию.

## Пример

```actionscript
var encoded = escape("red blue");
trace(encoded); // red%20blue
trace(unescape(encoded)); // red blue
```

## См. также

[unescape](unescape.md) · [getURL](getURL.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#escape%28%29)
