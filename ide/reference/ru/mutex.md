# mutex

[English](../en/mutex.md)

Создаёт и перечисляет локальные нативные мьютексы. Один мьютекс доступен контекстам VM, которые держат один и тот же дескриптор в процессе FlashVM.

## Результат и ошибки

Используйте [`new Mutex()`](types/Mutex.md) для создания [Mutex](types/Mutex.md), а [list](mutex.list.md) — для просмотра оболочек в текущем контексте. Критическая секция между [set](types/Mutex.set.md) и [reset](types/Mutex.reset.md) должна быть короткой.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

[Channel](types/Channel.md) · [thread.id](thread.id.md) · [Руководство по реализации](../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
