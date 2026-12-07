# thread.runSuspended

[English](../en/thread.runSuspended.md)

Подготовить поток со своей копией входных данных и поставить на паузу до начала выполнения функции.

## Синтаксис

```actionscript
thread.runSuspended(functionName:String[, input:Object]):Thread
```

## Параметры

- `functionName` — Точное имя зарегистрированной функции ActionScript. Собственная VM получает копии именованных определений.
- `input` — Необязательное значение. По умолчанию `undefined`. Снимок сохраняет циклы, а `ref` продолжает обращаться к общей ячейке. Для дополнительного обмена передайте `port.token` внутри входа.

## Результат и ошибки

Возвращает [Thread](types/Thread.md) в состоянии `0`. [Start](types/Thread.start.md) или [join](types/Thread.join.md) запускает исполнение. Отсутствие функции, ошибка копирования, неверные аргументы или исключительное монтирование файловой системы препятствуют запуску.

## Доступность

Расширение FlashVM. С версии 0.2015 вход и результат идут через отдельные частные очереди UniBus. Для запуска нужна [служба Styx](../../../flashVM/doc/STYX_RPC_LOCAL_CHANNELS.ru.md). Связка с DisVM использует ту же службу.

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
