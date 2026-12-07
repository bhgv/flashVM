# getTimer

[English](../en/getTimer.md)

Возвращает время, прошедшее с запуска ролика, в миллисекундах. Сравнивайте два значения для измерения короткого интервала.

## Синтаксис

```actionscript
getTimer() : Number
```

## Доступность

- Классический Flash Player 4–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот стандартный API в SWF версий 4–8. Самостоятельный плеер и плеер в связке с DisVM используют одну реализацию. Реализация появилась во FlashVM [0.620](../../../flashVM/doc/GET_TIMER.ru.md).

## Пример

```actionscript
var start = getTimer();
this.onMouseDown = function() {
    trace(getTimer() - start);
};
```

## См. также

[setTimeout](../../../flashVM/doc/TIMERS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#getTimer%28%29)
