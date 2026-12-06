# Channel.close

[English](../../en/types/Channel.close.md)

Закрыть общий нативный канал и разбудить ожидающих участников.

## Синтаксис

```actionscript
port.close():Void
```

## Результат и ошибки

Возвращает `undefined`. В обычной очереди памяти закрытие прекращает новые отправки, сохраняя принятые сообщения для чтения. Очередь `"ref"` при закрытии освобождает содержимое. Файловый канал закрывает дескриптор. Согласуйте закрытие с завершением последнего отправителя.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Принятое значение `42` можно прочитать после закрытия канала в памяти.

```actionscript
var port = channel.create(1);
port.send(42);
port.close();
trace(port.recv());
```

[Channel.send](Channel.send.md) · [Channel.recv](Channel.recv.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
