# thread.sleepUs

[English](../en/thread.sleepUs.md)

Приостановить вызывающий поток ОС. Короткую паузу можно поставить в рабочем потоке, пока ролик продолжает работу.

## Синтаксис

```actionscript
thread.sleepUs(microseconds:Number):Void
```

## Параметры

- `microseconds` — Конечная неотрицательная длительность в микросекундах. Среда умножает значение на 1, получая микросекунды, и отбрасывает дробную часть. Значение от верхней границы нативного unsigned long, делённой на этот множитель, недопустимо.

## Результат и ошибки

Возвращает `undefined` после паузы или ошибку при отмене потока. Ноль задаёт вызов без задержки. Среда разбивает паузу на интервалы до 1 мс для проверки отмены. Планировщик может разбудить поток позднее.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. Имя `sleepUs` доступно с 0.1990, имя `sleepus` совместимо.

## Пример

Запустите в локальном хосте FlashVM. Поток ждёт около 10 мс, затем владелец выводит `42`.

```actionscript
function delay(value) {
    thread.sleepUs(10000);
    return value;
}
var job = thread.run("delay", 42);
trace(job.join());
```

[thread.sleepMs](thread.sleepMs.md) · [Thread.stop](types/Thread.stop.md) · [Async.wait](Async.wait.md) · [Руководство по реализации](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
