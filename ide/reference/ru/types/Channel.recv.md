# Channel.recv

[English](../../en/types/Channel.recv.md)

Извлечь из канала следующее значение.

## Синтаксис

```actionscript
port.recv([flags:Number = 0]):Object
```

## Параметры

- `flags` — Ноль или пропуск выбирает обычный режим. [NOWAIT](../channel.NOWAIT.md) проверяет немедленную готовность, если канал её поддерживает.

## Результат и ошибки

Возвращает очередное значение, декодированное в контексте получателя. `NOWAIT` для пустой открытой очереди или конца файла даёт `undefined`, которое также может быть значением сообщения. Блокирующее чтение очереди ждёт данные, отмену или закрытие. Пустая закрытая очередь даёт ошибку. Для файла блокирующее чтение сообщает об EOF ошибкой.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Выведет `42`, затем `undefined`.

```actionscript
var port = channel.create(1);
port.send(42);
trace(port.recv());
trace(port.recv(channel.NOWAIT));
port.close();
```

[Channel.send](Channel.send.md) · [Channel.ready](Channel.ready.md) · [Руководство по реализации](../../../../flashVM/doc/AS_CHANNEL_OPTIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
