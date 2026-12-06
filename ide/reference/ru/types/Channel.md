# Channel

[English](../../en/types/Channel.md)

Очередь, возвращаемая [channel.create](../channel.create.md). Канал в памяти передаёт значения между контекстами одного процесса FlashVM.

## Результат и ошибки

Очередь в памяти хранит снимок графа для каждого сообщения. Передача идёт через [send](Channel.send.md) и [recv](Channel.recv.md). После завершения отправителей вызовите [close](Channel.close.md). Файловый адаптер и очередь ссылок одного контекста имеют свои формат и поведение при закрытии, описанные у метода создания.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

[Channel.pending](Channel.pending.md) · [Channel.ready](Channel.ready.md) · [Channel.waitDirections](Channel.waitDirections.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
