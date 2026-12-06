# Channel.pending

[English](../../en/types/Channel.pending.md)

Подсчитать сообщения, находящиеся сейчас в очереди памяти.

## Синтаксис

```actionscript
port.pending():Number
```

## Результат и ошибки

Возвращает моментальный снимок в виде неотрицательного целого. Отправители и получатели могут сразу изменить счётчик. Для файловых каналов операция не поддерживается.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Выведет `2`, пока никто не прочитал сообщения.

```actionscript
var port = channel.create(2);
port.send(10);
port.send(32);
trace(port.pending());
port.close();
```

[Channel.ready](Channel.ready.md) · [Channel.capacity](Channel.capacity.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
