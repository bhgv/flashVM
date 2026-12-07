# Channel.SRECORD

[English](../en/Channel.SRECORD.md)

Выбрать полную сериализованную запись на канале, который предоставляет представление S-записи.

## Синтаксис

```actionscript
Channel.SRECORD:Number = 4
```

## Результат и ошибки

Поддерживаемое чтение возвращает `SRecord`. Его байты включают оболочку записи. Именованному порту можно передать объект записи либо плотный массив байтов с одной корректной кодированной записью. Проверка формата сохраняется. [SRECORD_DATA](Channel.SRECORD_DATA.md) выбирает тело и несовместим с этим флагом.

## Доступность

Расширение FlashVM для AS1/AS2 с подключённой сессией Styx. Парная DesktopIDE использует для этой сессии DisVM.

## Пример

Отправьте совместимую запись в `/records`, чтобы увидеть длину полной сериализации.

```actionscript
var port = vfs.chan("/records");
var record = port.recv(Channel.SRECORD);
trace(record.bytes().length);
port.delete();
```

[Channel.SRECORD_DATA](Channel.SRECORD_DATA.md) · [vfs.chan](vfs.chan.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_CHAN_RECV.ru.md) · [Реализация](../../../flashVM/src/capi/channel_options.h)
