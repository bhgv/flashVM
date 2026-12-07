# Boolean

[English](../en/Boolean.md)

Преобразует значение в true или false. Вызов Boolean(value) возвращает примитив. Вызов new Boolean(value) создаёт объект-обёртку.

## Синтаксис

```actionscript
Boolean([value:Object])
```

## Параметры

- `value` — Преобразуемое значение. Конструктор без аргумента сохраняет false.

## Результат и поведение

Во FlashVM 0.192 уточнено преобразование строк. В SWF 4–6 строка сначала преобразуется в число. В SWF 7–8 непустая строка даёт true.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var flag = new Boolean(false);
trace(flag.valueOf()); // false
trace(Boolean(1)); // true
```

## См. также

[Boolean.valueOf](Boolean.valueOf.md) · [Boolean.toString](Boolean.toString.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/BOOLEAN_LEGACY_CONVERSION.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Boolean.html)
