# isNaN

[English](../en/isNaN.md)

Преобразует значение в число и проверяет, получился ли NaN. Подходит для проверки текста при числовом преобразовании.

## Синтаксис

```actionscript
isNaN(expression:Object) : Boolean
```

## Параметры

- `expression` — Значение для преобразования и проверки.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот стандартный API в SWF версий 5–8. Самостоятельный плеер и плеер в связке с DisVM используют одну реализацию.

## Пример

```actionscript
trace(isNaN("42")); // false
trace(isNaN("blue")); // true
```

## См. также

[isFinite](isFinite.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#isNaN%28%29)
