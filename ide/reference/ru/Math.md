# Math

[English](../en/Math.md)

Выполняет тригонометрические и числовые операции над Number. Общий объект Math содержит π, константы для логарифмов и квадратных корней.

## Синтаксис

```actionscript
Math
```

## Результат и поведение

FlashVM преобразует первые два аргумента по порядку. min и max сравнивают только эти два значения. Для большего числа значений вложите вызовы.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var degrees = 30;
var radians = degrees * Math.PI / 180;
trace(Math.round(100 * Math.sin(radians))); // 50
```

## См. также

[Math.sin](Math.sin.md) · [Math.PI](Math.PI.md) · [Math.round](Math.round.md) · [Number](Number.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html)
