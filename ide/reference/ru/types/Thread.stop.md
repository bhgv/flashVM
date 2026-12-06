# Thread.stop

[English](../../en/types/Thread.stop.md)

Запросить кооперативную остановку, разбудив ещё приостановленный поток.

## Синтаксис

```actionscript
job.stop():Void
```

## Результат и ошибки

Возвращает `undefined` после сохранения запроса. AVM1 проверяет его на контрольных точках инструкций, а поддерживаемые блокирующие операции — при ожидании. Нативные колбэки должны участвовать в отмене. Для завершения очистки и получения ошибки вызовите [join](Thread.join.md).

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

[thread.stopRequested](../thread.stopRequested.md) · [Thread.state](Thread.state.md) · [AsyncTask.cancel](../AsyncTask.cancel.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
