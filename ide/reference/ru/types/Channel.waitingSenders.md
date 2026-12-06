# Channel.waitingSenders

[English](../../en/types/Channel.waitingSenders.md)

Прочитать текущее состояние потоков, ожидающих места или приёма сообщения у локального канала в процессе.

## Синтаксис

```actionscript
port.waitingSenders():Number
```

## Результат и ошибки

Возвращает число ожидающих отправителей. Снимок не ждёт участника и не резервирует сообщение. Файловые и удалённые каналы отклоняют запрос.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Новая очередь без ожидающих потоков выведет `0`.

```actionscript
var port = channel.create(1);
trace(port.waitingSenders());
port.close();
```

[Channel.pending](Channel.pending.md) · [Channel.ready](Channel.ready.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/include/flashvm/channel.h)
