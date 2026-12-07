# vfs.pack

[English](STYX_RPC_PACK_VAL.md) · [Реализация](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
vfs.pack(value [, flags])
```

Передайте значение, готовый `SRecord` или `SRecordData`. По умолчанию
и с `Channel.SRECORD` результатом будет полный `SRecord`.
`Channel.SRECORD_DATA` выдаёт тело с метаданными. Готовая запись сохраняет
свои байты. Самостоятельное тело получает тег байтов. `Channel.COPY`
считывает живые члены обычного графа в снимок. При передаче по ссылке
представление удерживает аренду живых ячеек. Кадр ограничен 8192 байтами. Неверный флаг или недоступная ссылка вызывает ошибку.

```actionscript
var record = vfs.pack("OK");
var body = vfs.pack("OK", Channel.SRECORD_DATA);
port.send(record);
port.send(body);
```

Используйте `record.bytes()`, если параметр RPC объявлен массивом байтов и должен содержать полный кадр. [vfs.unpack](STYX_RPC_UNPACK_VAL.ru.md)
