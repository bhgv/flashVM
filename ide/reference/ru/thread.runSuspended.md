# thread.runSuspended

[English](../en/thread.runSuspended.md)

Подготовить поток со своей копией входных данных и поставить на паузу до начала выполнения функции.

## Синтаксис

```actionscript
thread.runSuspended(functionName:String[, input:Object[, sharedChannel:Channel]]):Thread
```

## Параметры

- `functionName` — Точное имя зарегистрированной функции ActionScript. Собственная VM получает копии именованных определений.
- `input` — Необязательное сериализуемое значение для функции. При пропуске передаётся `undefined`. Копирование происходит при этом вызове, до `start()`.
- `sharedChannel` — Необязательный нативный [Channel](types/Channel.md), доступный потоку как `sharedChannel`. Для работы без общего канала опустите аргумент.

## Результат и ошибки

Возвращает [Thread](types/Thread.md) в состоянии `0`. [Start](types/Thread.start.md) или [join](types/Thread.join.md) запускает исполнение. Отсутствие функции, ошибка копирования, неверные аргументы или исключительное монтирование файловой системы препятствуют запуску.

## Доступность

Расширение FlashVM. Имя `runSuspended` в camelCase доступно с 0.1990. Старое имя `run_suspended` совместимо. Используйте обычный контекст FlashVM с `fvm_extensions_install` без исключительного монтирования в корне.

## Пример

Запустите в локальном хосте FlashVM. Владелец выведет исходное значение `42` из копии потока.

```actionscript
function readValue(input) {
    return input.value;
}
var data = [];
data.value = 42;
var job = thread.runSuspended("readValue", data);
data.value = 7;
trace(job.join());
```

[thread.run](thread.run.md) · [Thread.state](types/Thread.state.md) · [Руководство по реализации](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
