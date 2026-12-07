# Boolean.valueOf

[English](../en/Boolean.valueOf.md)

Возвращает примитив Boolean из объекта-обёртки. Используйте его при проверке сохранённого значения.

## Синтаксис

```actionscript
valueOf():Boolean
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var flag = new Boolean(false);
trace(flag.valueOf()); // false
```

## См. также

[Boolean](Boolean.md) · [Boolean.toString](Boolean.toString.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/BOOLEAN_LEGACY_CONVERSION.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Boolean.html#valueOf%28%29)
