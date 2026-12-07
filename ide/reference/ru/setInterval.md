# setInterval

[English](../en/setInterval.md)

Планирует повторяющийся вызов на потоке владельца контекста FlashVM. Запоздалый опрос выдаёт один вызов и начинает следующий интервал от времени опроса.

## Синтаксис

```actionscript
setInterval(callback:Function, delay:Number, [...arguments]):Number
setInterval(object:Object, method:String, delay:Number, [...arguments]):Number
```

## Параметры

- `callback` — Функция из текущего контекста для вызова по истечении задержки.
- `delay` — Конечная задержка от 1 до 2147483647 мс. Допустимая дробная величина округляется вниз.
- `arguments` — Необязательные аргументы вызова, неглубокие снимки значений.
- `object` — Получатель метода из текущего контекста во второй форме.
- `method` — Непустое строковое имя метода. Разрешается на момент доставки.

## Результат и поведение

Возвращает положительный идентификатор контекста. Удерживает объекты аргументов и обработчик до отмены. При завершении вызовите clearInterval.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.621. Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

Запустите как SWF 8 в плеере с опросом таймеров. Таймер очистки отменяет повторяющийся вызов примерно через 2,5 секунды.

```actionscript
var tick = function() { trace("tick"); };
var repeating = setInterval(tick, 1000);
var cleanup = setTimeout(function() { clearInterval(repeating); }, 2500);
```

## См. также

[clearInterval](clearInterval.md) · [setTimeout](setTimeout.md) · [getTimer](getTimer.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/TIMERS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#setInterval%28%29)
