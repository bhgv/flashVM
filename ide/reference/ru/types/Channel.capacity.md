# Channel.capacity

[English](../../en/types/Channel.capacity.md)

Изменить предел числа сообщений в очереди канала в памяти.

## Синтаксис

```actionscript
port.capacity(limit:Number):Void
```

## Параметры

- `limit` — Неотрицательное целое в пределах нативного размера очереди. Ноль означает очередь без ограничения числа сообщений.

## Результат и ошибки

Возвращает `undefined`. При уменьшении лимита уже принятые сообщения сохраняются. Увеличение может разбудить отправителей, ждущих свободный слот. Файловые каналы отклоняют операцию.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

После расширения вторая отправка помещается. Сумма равна `42`.

```actionscript
var port = channel.create(1);
port.send(20);
port.capacity(2);
port.send(22);
trace(port.recv() + port.recv());
port.close();
```

[Channel.pending](Channel.pending.md) · [Channel.send](Channel.send.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
