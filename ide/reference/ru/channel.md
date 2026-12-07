# channel

[English](../en/channel.md)

Создаёт очереди в процессе, очереди ссылок и файловые каналы с сериализацией. Выбирайте флаги, поддерживаемые конкретным каналом.

## Результат и ошибки

Метод [create](types/Channel.md) выбирает вид канала. [NOWAIT](channel.NOWAIT.md) проверяет готовность, а [COPY](channel.COPY.md), [SRECORD](channel.SRECORD.md) и [SRECORD_DATA](channel.SRECORD_DATA.md) предназначены для указанных каналов Styx.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

[Channel](types/Channel.md) · [ref](../../../flashVM/doc/AS_VARIABLE_REFS.ru.md) · [Руководство по реализации](../../../flashVM/doc/AS_CHANNEL_OPTIONS.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
