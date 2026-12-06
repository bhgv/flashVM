# thread

[English](../en/thread.md)

Запускает именованную функцию в собственном контексте VM и отдельном потоке ОС. Возвращаемый [Thread](types/Thread.md) позволяет запустить, остановить, проверить состояние или дождаться потока.

## Результат и ошибки

Поток получает копию входных данных и, если указан, канал внутри процесса. Для лексических захватов и уведомления владельца есть [Async](Async.md). В ролике с исключительным файловым монтированием используйте [Async.run](Async.run.md) или `asinc`, чтобы сохранить доступ к смонтированной VFS.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

[thread.run](thread.run.md) · [thread.runSuspended](thread.runSuspended.md) · [thread.join](thread.join.md) · [thread.sleepMs](thread.sleepMs.md) · [Руководство по реализации](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
