# unescape

[English](../en/unescape.md)

Декодирует текст с процентными последовательностями, полученный через escape. Процентные последовательности обозначают байты кодированного текста.

## Синтаксис

```actionscript
unescape(string:String) : String
```

## Параметры

- `string` — Текст для декодирования.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот стандартный API в SWF версий 5–8. Самостоятельный плеер и плеер в связке с DisVM используют одну реализацию.

## Пример

```actionscript
trace(unescape("red%20blue")); // red blue
```

## См. также

[escape](escape.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#unescape%28%29)
