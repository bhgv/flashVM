# setTimeout

[English](../en/setTimeout.md)

Планирует однократный вызов функции на потоке владельца контекста. Запись таймера удаляется до запуска обработчика.

## Синтаксис

```actionscript
setTimeout(callback:Function, delay:Number, [...arguments]):Number
```

## Параметры

- `callback` — Функция из текущего контекста для вызова по истечении задержки.
- `delay` — Конечная задержка от 1 до 2147483647 мс. Допустимая дробная величина округляется вниз.
- `arguments` — Необязательные аргументы вызова, неглубокие снимки значений.

## Результат и поведение

Возвращает положительный идентификатор для clearTimeout. Доставкой управляет опрос таймеров хостом, поэтому вызов может произойти позже заданной задержки.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.621. Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var ready = function(message) { trace(message); };
var pending = setTimeout(ready, 500, "Ready");
```

## См. также

[clearTimeout](clearTimeout.md) · [setInterval](setInterval.md) · [getTimer](getTimer.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/TIMERS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#setTimeout%28%29)
