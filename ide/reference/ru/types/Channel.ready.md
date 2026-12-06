# Channel.ready

[English](../../en/types/Channel.ready.md)

Проверить, может ли канал в памяти выдать сообщение сейчас.

## Синтаксис

```actionscript
port.ready():Boolean
```

## Результат и ошибки

Возвращает снимок готовности без извлечения или резервирования. Другой получатель может забрать сообщение раньше вашего [recv](Channel.recv.md). Файловый адаптер проверяет наличие оставшихся байтов, а запись проверяет при чтении.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

С одним участником очередь вернёт `true` до чтения значения.

```actionscript
var port = channel.create(1);
port.send(42);
trace(port.ready());
port.close();
```

[Channel.recv](Channel.recv.md) · [Channel.pending](Channel.pending.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
