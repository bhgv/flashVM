# Channel.close

[English](../../en/types/Channel.close.md)

Закрыть участие в канале.

## Синтаксис

```actionscript
port.close():Void
```

## Результат и ошибки

Возвращает `undefined`. В парной сессии Styx закрывает fid этого объекта.
Другие участники могут дочитать очередь. Последнее закрытие освобождает
очередь и удержания непрочитанных записей. Ссылки с отдельными арендами
остаются доступны. Локальный адаптер без Styx закрывает общий нативный канал.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Второй участник той же сессии выводит `42` после закрытия отправителя.

```actionscript
var port = new Channel(1);
var peer = new Channel(port.token);
port.send(42);
port.close();
trace(peer.recv());
peer.close();
```

[Channel.send](Channel.send.md) · [Channel.recv](Channel.recv.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
