# Thread

[English](../../en/types/Thread.md)

Объект, возвращаемый [thread.run](../thread.run.md) и [thread.runSuspended](../thread.runSuspended.md). Принадлежит контексту, запустившему именованный поток.

## Результат и ошибки

Используйте [state](Thread.state.md) или [ret](Thread.ret.md) для опроса и [join](Thread.join.md), чтобы получить результат по завершении. Оболочка хранит декодированный результат. При сборке оболочки среда запрашивает остановку и освобождает нативный поток. Храните ссылку до явного ожидания.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

[Thread.id](Thread.id.md) · [Thread.start](Thread.start.md) · [Thread.stop](Thread.stop.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
