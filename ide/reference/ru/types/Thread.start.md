# Thread.start

[English](../../en/types/Thread.start.md)

Разрешить приостановленному потоку начать выполнение именованной функции.

## Синтаксис

```actionscript
job.start():Void
```

## Результат и ошибки

Возвращает `undefined` после запроса запуска, не дожидаясь функции. Повторный запуск безопасен. [Join](Thread.join.md) тоже запускает приостановленный поток.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Запустите в локальном хосте FlashVM. По завершении ожидания владелец выведет `42`.

```actionscript
function identity(value) {
    return value;
}
var job = thread.runSuspended("identity", 42);
job.start();
trace(job.join());
```

[Thread.state](Thread.state.md) · [thread.runSuspended](../thread.runSuspended.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
