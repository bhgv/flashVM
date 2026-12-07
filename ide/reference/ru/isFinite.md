# isFinite

[English](../en/isFinite.md)

Преобразует значение в число и проверяет его конечность. Тест возвращает false для NaN и обеих бесконечностей.

## Синтаксис

```actionscript
isFinite(expression:Object) : Boolean
```

## Параметры

- `expression` — Значение для преобразования и проверки.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот стандартный API в SWF версий 5–8. Самостоятельный плеер и плеер в связке с DisVM используют одну реализацию.

## Пример

```actionscript
trace(isFinite("42")); // true
trace(isFinite(1 / 0)); // false
```

## См. также

[isNaN](isNaN.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#isFinite%28%29)
