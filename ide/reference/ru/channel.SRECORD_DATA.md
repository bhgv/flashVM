# channel.SRECORD_DATA

[English](../en/channel.SRECORD_DATA.md)

Выбрать представление полезных данных сериализованной записи на совместимом канале.

## Синтаксис

```actionscript
channel.SRECORD_DATA:Number = 8
```

## Результат и ошибки

Поддерживаемое чтение возвращает `SRecordData`. Его байты не включают оболочку записи. На именованном канале плотный массив целых `0..255` отправляет непрозрачный байтовый блок. [SRECORD](channel.SRECORD.md) выбирает полную запись и несовместим с этим флагом.

## Доступность

Расширение FlashVM для AS1/AS2 с подключённой сессией Styx. Парная DesktopIDE использует для этой сессии DisVM.

## Пример

При ожидающем получателе на `/records` отправьте тело из двух байтов. Чтение в том же представлении позволяет проверить их.

```actionscript
var port = vfs.chan("/records");
port.send([0, 255], channel.SRECORD_DATA);
port.delete();
```

[channel.SRECORD](channel.SRECORD.md) · [vfs.chan](vfs.chan.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_NAMED_SEND.ru.md) · [Реализация](../../../flashVM/src/capi/channel_options.h)
